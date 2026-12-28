#include "VoiceKernel.h"

#include "BandLimit.h"
#include "CrossModulation.h"
#include "MathUtil.h"
#include "Simd.h"

namespace polysub
{

using namespace simd;

namespace
{

constexpr float toHalfCycles = 1.0f / 2147483648.0f;

// ---- Lanes <-> voices ----------------------------------------------------------------------------------

/** Moves `n` values (rounded up to a multiple of 4) of four voices into lanes. */
template <typename Get>
void gather(const Get& get, int n, F4* out)
{
    for (int k = 0; k < n; k += 4)
    {
        for (int l = 0; l < 4; ++l)
            out[k + l] = F4::load(get(l) + k);
        transpose(out[k], out[k + 1], out[k + 2], out[k + 3]);
    }
}

struct Lanes
{
    F4 f[VoiceDsp::numFloatState];
    I4 u[VoiceDsp::numIntState];

    void load(const KernelGroup& g)
    {
        gather([&](int l) { return g.voice[l]->f; }, VoiceDsp::numFloatRaw, f);
        for (int k = 0; k < VoiceDsp::numIntRaw; ++k)
        {
            const std::uint32_t lane[4] = { g.voice[0]->u[k], g.voice[1]->u[k], g.voice[2]->u[k],
                                            g.voice[3]->u[k] };
            u[k] = I4::load(lane);
        }
    }
    void store(const KernelGroup& g) const
    {
        for (int k = 0; k < VoiceDsp::numFloatRaw; k += 4)
        {
            F4 row[4] = { f[k], f[k + 1], f[k + 2], f[k + 3] };
            transpose(row[0], row[1], row[2], row[3]);
            for (int l = 0; l < 4; ++l)
                row[l].store(g.voice[l]->f + k);
        }
        for (int k = 0; k < VoiceDsp::numIntRaw; ++k)
        {
            std::uint32_t lane[4];
            u[k].store(lane);
            for (int l = 0; l < 4; ++l)
                g.voice[l]->u[k] = lane[l];
        }
    }
};

// ---- Filters --------------------------------------------------------------------------------------------------

I4 nextRandom(I4& state)
{
    state = state ^ shl<13>(state);
    state = state ^ shr<17>(state);
    state = state ^ shl<5>(state);
    return state;
}
/** Uniform -1..1 */
F4 toBipolar(I4 r) { return toFloatSigned(r ^ I4(0x80000000u)) * F4(toHalfCycles); }

/** Low-pass in front of Core A: passes 20 kHz within 0.05 dB, 60 dB down from 28 kHz at
    fo = 96 kHz. The saturation turns
    everything it is fed into new overtones; what lies above the hearing range would fold back into it. An
    elliptic filter of the sixth order, frequencies relative to the edge of the pass band. */
void runBandLimit(float edge, Lanes& v, int state, F4* x, int n)
{
    struct Section
    {
        float frequency, damping, highShare; ///< y = lp + highShare * hp
    };
    static constexpr Section sections[numBandSections] = {
        { 0.651752f, 1.682953f, 0.013466f },
        { 0.918510f, 0.702193f, 0.180011f },
        { 1.072131f, 0.179822f, 0.414903f },
    };
    for (int k = 0; k < numBandSections; ++k)
    {
        F4 s1 = v.f[state + 2 * k], s2 = v.f[state + 2 * k + 1];
        const float gain = edge * sections[k].frequency;
        const F4 g(gain), a(sections[k].damping + gain), high(sections[k].highShare);
        const F4 h(1.0f / (1.0f + gain * (sections[k].damping + gain)));
        for (int i = 0; i < n; ++i)
        {
            const F4 hp = (x[i] - a * s1 - s2) * h;
            const F4 v1 = g * hp, bp = v1 + s1;
            s1 = bp + v1;
            const F4 v2 = g * bp, lp = v2 + s2;
            s2 = lp + v2;
            x[i] = lp + high * hp;
        }
        v.f[state + 2 * k] = s1;
        v.f[state + 2 * k + 1] = s2;
    }
}

/** A saturating stage without memory, with little aliasing: every sample is the mean of `curve` over the
    straight line from the sample before to this one (three-point Gauss quadrature). That takes 2 dB from
    20 kHz at fo = 96 kHz; a one-pole filter gives them back within 0.4 dB. */
template <typename Curve>
void runSaturation(const Curve& curve, Lanes& v, int state, const F4* in, int n, F4* out)
{
    F4 before = v.f[state], y = v.f[state + 1];
    const F4 half(0.5f), offset(0.387298335f), outer(5.0f / 12.0f), middle(2.0f / 3.0f), back(0.5f);
    for (int i = 0; i < n; ++i)
    {
        const F4 centre = half * (in[i] + before), reach = offset * (in[i] - before);
        before = in[i];
        // The weights 5/18, 8/18, 5/18 times 1 + back
        y = outer * (curve(centre - reach) + curve(centre + reach)) + middle * curve(centre) - back * y;
        out[i] = y;
    }
    v.f[state] = before;
    v.f[state + 1] = y;
}

/** Clipping of an operational amplifier at +-`limit`, with a knee from 80 to 120 % of it that is smooth in the
    first and second derivative. */
struct Clip
{
    F4 knee, width, perWidth;
    explicit Clip(float limit) : knee(0.8f * limit), width(0.4f * limit), perWidth(1.0f / (0.4f * limit)) {}
    F4 operator()(F4 x) const
    {
        const F4 a = abs(x), one(1.0f);
        const F4 s = clamp((a - knee) * perWidth, F4(0.0f), one);
        const F4 y = min(a, knee) + width * s * (one - s * s * (one - F4(0.5f) * s));
        return asFloat(asInt(y) | (asInt(x) & I4(0x80000000u)));
    }
};

constexpr float stateLimit = 64.0f;
/** The filter at twice the rate moves so little from sample to sample that one Newton step is enough. Above this g,
    15 kHz at 192 kHz, a second one keeps a filter near the edge of oscillation from whistling. */
constexpr float oneIterationUpTo = 0.25f;
/** Uniform noise of this amplitude has an RMS of 1e-5. */
constexpr float noiseFloor = 1.7320508e-5f;

/** Core A. Zero-delay feedback with trapezoidal integrators; Newton steps on the whole loop.
    `Averaged` (OTA form without asymmetry only): the feedback drives the first section far into its saturation,
    and the overtones of that fold back onto the tone of a self-oscillating filter. The section then takes the mean
    of its current while its voltage moves in a straight line from sample to sample (Gauss, three points) instead of
    the mean of the two ends. For small signals both are the same. */
template <int Iterations, bool Ladder, bool Averaged = false>
void runCascade(const KernelParams& p, Lanes& v, int n, const F4* in, const F4* gs, F4 k, F4 kStep, F4* out)
{
    F4 s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], s3 = v.f[VoiceDsp::FsS3], s4 = v.f[VoiceDsp::FsS4];
    F4 y1 = v.f[VoiceDsp::FsY1], y2 = v.f[VoiceDsp::FsY2], y3 = v.f[VoiceDsp::FsY3], y4 = v.f[VoiceDsp::FsY4];
    const F4 vs(p.vs), ivs(1.0f / p.vs), vf(p.vf), ivf(1.0f / p.vf), one(1.0f), comp(p.compensation);
    const F4 a0(p.weights[0]), a1(p.weights[1]), a2(p.weights[2]), a3(p.weights[3]), a4(p.weights[4]);
    const F4 limit(stateLimit);
    static_assert(!(Ladder && Averaged));
    F4 across = v.f[VoiceDsp::FsD1], gBefore = v.f[VoiceDsp::FsG1];
    // Asymmetric cells: tanh(z + bias) - tanh(bias). The constant parts are added to the states and to u.
    const F4 biasS(p.biasS), biasF(p.biasF), restS(p.vs * std::tanh(p.biasS)), restF(p.vf * std::tanh(p.biasF));

    F4 before1 = v.f[VoiceDsp::FsBefore1], before2 = v.f[VoiceDsp::FsBefore2], before3 = v.f[VoiceDsp::FsBefore3],
       before4 = v.f[VoiceDsp::FsBefore4];
    for (int i = 0; i < n; ++i)
    {
        k += kStep;
        const F4 g = gs[i];
        const F4 u = (one + comp * k) * in[i] + k * restF;
        const F4 idle = g * restS;
        const F4 e1 = s1 - idle, e2 = s2 - idle, e3 = s3 - idle, e4 = s4 - idle;
        const F4 start = y1, gMean = F4(0.5f) * (gBefore + g); // the mean g of the averaged form
        F4 y0;
        const F4 last1 = y1, last2 = y2, last3 = y3, last4 = y4;
        if constexpr (Iterations == 1)
        {
            // A start in the direction of the last sample replaces the second step.
            y1 += y1 - before1;
            y2 += y2 - before2;
            y3 += y3 - before3;
            y4 += y4 - before4;
        }
        before1 = last1;
        before2 = last2;
        before3 = last3;
        before4 = last4;

        for (int iteration = 0; iteration < Iterations; ++iteration)
        {
            const F4 tf = tanh(y4 * ivf + biasF);
            const F4 df = one - tf * tf;
            const F4 fb = vf * tf;
            y0 = u - k * fb;

            F4 slope1, slope2, slope3, slope4; // g * derivative of the section current for its own output
            F4 b1, b2, b3, b4;                 // constant part of each section
            F4 drive1, drive2, drive3, drive4; // g * derivative for the section's input
            if constexpr (Ladder)
            {
                const F4 t0 = tanh(y0 * ivs), t1 = tanh(y1 * ivs), t2 = tanh(y2 * ivs), t3 = tanh(y3 * ivs),
                         t4 = tanh(y4 * ivs);
                drive1 = g * (one - t0 * t0);
                slope1 = drive2 = g * (one - t1 * t1);
                slope2 = drive3 = g * (one - t2 * t2);
                slope3 = drive4 = g * (one - t3 * t3);
                slope4 = g * (one - t4 * t4);
                const F4 gvs = g * vs;
                b1 = s1 + gvs * (t0 - t1) - drive1 * y0 + slope1 * y1;
                b2 = s2 + gvs * (t1 - t2) - drive2 * y1 + slope2 * y2;
                b3 = s3 + gvs * (t2 - t3) - drive3 * y2 + slope3 * y3;
                b4 = s4 + gvs * (t3 - t4) - drive4 * y3 + slope4 * y4;
            }
            else
            {
                const F4 d1 = y0 - y1, d2 = y1 - y2, d3 = y2 - y3, d4 = y3 - y4;
                const F4 t2 = tanh(d2 * ivs + biasS), t3 = tanh(d3 * ivs + biasS), t4 = tanh(d4 * ivs + biasS);
                const F4 gvs = g * vs;
                if constexpr (Averaged)
                {
                    // Points on the line, and their weights times 2
                    constexpr float first = 0.112701665f, last = 1.0f - first;
                    constexpr float outer = 5.0f / 9.0f, middle = 8.0f / 9.0f;
                    const F4 path = d1 - across;
                    const F4 ta = tanh((across + F4(first) * path) * ivs);
                    const F4 tb = tanh((across + F4(0.5f) * path) * ivs);
                    const F4 tc = tanh((across + F4(last) * path) * ivs);
                    slope1 = gMean
                             * (F4(first * outer) * (one - ta * ta) + F4(0.5f * middle) * (one - tb * tb)
                                + F4(last * outer) * (one - tc * tc));
                    b1 = start + gMean * vs * (F4(outer) * (ta + tc) + F4(middle) * tb) - slope1 * d1;
                }
                else
                {
                    const F4 t1 = tanh(d1 * ivs + biasS);
                    slope1 = g * (one - t1 * t1);
                    b1 = e1 + gvs * t1 - slope1 * d1;
                }
                drive1 = slope1;
                slope2 = drive2 = g * (one - t2 * t2);
                slope3 = drive3 = g * (one - t3 * t3);
                slope4 = drive4 = g * (one - t4 * t4);
                b2 = e2 + gvs * t2 - slope2 * d2;
                b3 = e3 + gvs * t3 - slope3 * d3;
                b4 = e4 + gvs * t4 - slope4 * d4;
            }

            // y_i = (drive_i * y_(i-1) + b_i) / (1 + slope_i), and y0 = u - k (fb + df (y4 - y4 old))
            const F4 q1 = one + slope1, q2 = one + slope2, q3 = one + slope3, q4 = one + slope4;
            const F4 q12 = q1 * q2, q34 = q3 * q4;
            const F4 inv = one / (q12 * q34);
            const F4 r1 = inv * q34 * q2, r2 = inv * q34 * q1, r3 = inv * q12 * q4, r4 = inv * q12 * q3;
            const F4 A1 = drive1 * r1, A2 = drive2 * r2, A3 = drive3 * r3, A4 = drive4 * r4;
            const F4 B1 = b1 * r1, B2 = b2 * r2, B3 = b3 * r3, B4 = b4 * r4;
            const F4 loop = A1 * A2 * A3 * A4;
            const F4 rest = ((B1 * A2 + B2) * A3 + B3) * A4 + B4;
            const F4 offset = u - k * (fb - df * y4);
            const F4 y4n = (loop * offset + rest) / (one + loop * k * df);
            y0 = offset - k * df * y4n;
            y1 = A1 * y0 + B1;
            y2 = A2 * y1 + B2;
            y3 = A3 * y2 + B3;
            y4 = y4n;
        }

        // The current of a section cannot exceed its saturation, whatever the iteration has left over.
        const F4 range = g * vs * F4(Ladder ? 2.0f : 1.0f);
        const F4 least = F4(0.0f) - range - idle, most = range - idle;
        const F4 c2 = clamp(y2 - s2, least, most), c3 = clamp(y3 - s3, least, most),
                 c4 = clamp(y4 - s4, least, most);
        if constexpr (Averaged)
        {
            // The current of the whole sample, twice that of one end
            const F4 whole = F4(2.0f) * gMean * vs;
            y1 = clamp(start + clamp(y1 - start, F4(0.0f) - whole, whole), F4(0.0f) - limit, limit);
        }
        else
        {
            const F4 c1 = clamp(y1 - s1, least, most);
            y1 = s1 + c1;
            s1 = clamp(y1 + c1, F4(0.0f) - limit, limit);
        }
        across = y0 - y1;
        gBefore = g;
        y2 = s2 + c2;
        y3 = s3 + c3;
        y4 = s4 + c4;
        s2 = clamp(y2 + c2, F4(0.0f) - limit, limit);
        s3 = clamp(y3 + c3, F4(0.0f) - limit, limit);
        s4 = clamp(y4 + c4, F4(0.0f) - limit, limit);
        out[i] = a0 * y0 + a1 * y1 + a2 * y2 + a3 * y3 + a4 * y4;
    }
    // The state of the other form, for a change of the style
    if constexpr (Averaged)
        s1 = y1 + gBefore * vs * tanh(across * ivs);
    v.f[VoiceDsp::FsBefore1] = before1;
    v.f[VoiceDsp::FsBefore2] = before2;
    v.f[VoiceDsp::FsBefore3] = before3;
    v.f[VoiceDsp::FsBefore4] = before4;
    v.f[VoiceDsp::FsD1] = across;
    v.f[VoiceDsp::FsG1] = gBefore;
    v.f[VoiceDsp::FsS1] = s1;
    v.f[VoiceDsp::FsS2] = s2;
    v.f[VoiceDsp::FsS3] = s3;
    v.f[VoiceDsp::FsS4] = s4;
    v.f[VoiceDsp::FsY1] = y1;
    v.f[VoiceDsp::FsY2] = y2;
    v.f[VoiceDsp::FsY3] = y3;
    v.f[VoiceDsp::FsY4] = y4;
}

/** Core A in OTA form with the first section out of the circuit: its output is the input node, the loop runs
    through sections 2 to 4, and the weights a0..a3 belong to the node and to those three outputs. The state
    of the first section follows the node, so that the section takes over at rest when a mode with four sections
    is chosen. */
template <int Iterations>
void runShortCascade(const KernelParams& p, Lanes& v, int n, const F4* in, const F4* gs, F4 k, F4 kStep, F4* out)
{
    F4 s2 = v.f[VoiceDsp::FsS2], s3 = v.f[VoiceDsp::FsS3], s4 = v.f[VoiceDsp::FsS4];
    F4 y1 = v.f[VoiceDsp::FsY1], y2 = v.f[VoiceDsp::FsY2], y3 = v.f[VoiceDsp::FsY3], y4 = v.f[VoiceDsp::FsY4];
    const F4 vs(p.vs), ivs(1.0f / p.vs), vf(p.vf), ivf(1.0f / p.vf), one(1.0f), comp(p.compensation);
    const F4 a0(p.weights[0]), a1(p.weights[1]), a2(p.weights[2]), a3(p.weights[3]);
    const F4 limit(stateLimit), minusLimit(-stateLimit);

    for (int i = 0; i < n; ++i)
    {
        k += kStep;
        const F4 g = gs[i], gvs = g * vs;
        const F4 u = (one + comp * k) * in[i];

        for (int iteration = 0; iteration < Iterations; ++iteration)
        {
            const F4 tf = tanh(y4 * ivf);
            const F4 df = one - tf * tf;
            y1 = u - k * vf * tf;

            const F4 d2 = y1 - y2, d3 = y2 - y3, d4 = y3 - y4;
            const F4 t2 = tanh(d2 * ivs), t3 = tanh(d3 * ivs), t4 = tanh(d4 * ivs);
            const F4 slope2 = g * (one - t2 * t2), slope3 = g * (one - t3 * t3), slope4 = g * (one - t4 * t4);

            // y_i = (slope_i * y_(i-1) + b_i) / (1 + slope_i), and y1 = u - k (Vf tf + df (y4 - y4 old))
            const F4 q2 = one + slope2, q3 = one + slope3, q4 = one + slope4;
            const F4 inv = one / (q2 * q3 * q4);
            const F4 r2 = inv * q3 * q4, r3 = inv * q2 * q4, r4 = inv * q2 * q3;
            const F4 A2 = slope2 * r2, A3 = slope3 * r3, A4 = slope4 * r4;
            const F4 B2 = (s2 + gvs * t2 - slope2 * d2) * r2;
            const F4 B3 = (s3 + gvs * t3 - slope3 * d3) * r3;
            const F4 B4 = (s4 + gvs * t4 - slope4 * d4) * r4;
            const F4 loop = A2 * A3 * A4;
            const F4 rest = (B2 * A3 + B3) * A4 + B4;
            const F4 offset = y1 + k * df * y4;
            y4 = (loop * offset + rest) / (one + loop * k * df);
            y1 = offset - k * df * y4;
            y2 = A2 * y1 + B2;
            y3 = A3 * y2 + B3;
        }

        // As above: no section current beyond its saturation.
        const F4 least = F4(0.0f) - gvs;
        const F4 c2 = clamp(y2 - s2, least, gvs), c3 = clamp(y3 - s3, least, gvs),
                 c4 = clamp(y4 - s4, least, gvs);
        y2 = s2 + c2;
        y3 = s3 + c3;
        y4 = s4 + c4;
        s2 = clamp(y2 + c2, minusLimit, limit);
        s3 = clamp(y3 + c3, minusLimit, limit);
        s4 = clamp(y4 + c4, minusLimit, limit);
        out[i] = a0 * y1 + a1 * y2 + a2 * y3 + a3 * y4;
    }
    y1 = clamp(y1, minusLimit, limit);
    v.f[VoiceDsp::FsS1] = y1;
    v.f[VoiceDsp::FsD1] = F4(0.0f);
    v.f[VoiceDsp::FsG1] = gs[n - 1];
    v.f[VoiceDsp::FsS2] = s2;
    v.f[VoiceDsp::FsS3] = s3;
    v.f[VoiceDsp::FsS4] = s4;
    v.f[VoiceDsp::FsY1] = y1;
    v.f[VoiceDsp::FsY2] = y2;
    v.f[VoiceDsp::FsY3] = y3;
    v.f[VoiceDsp::FsY4] = y4;
}

/** Core B. `damp` is 1/Q. */
template <int Iterations>
void runSvf(const KernelParams& p, Lanes& v, int n, const F4* in, const F4* gs, F4 damp, F4 dampStep, F4* out)
{
    F4 s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], bp = v.f[VoiceDsp::FsY1];
    const F4 vs(p.vs), ivs(1.0f / p.vs), one(1.0f), limit(stateLimit);
    const F4 leastBandpass(static_cast<float>(1.0 / bandpassQ));
    for (int i = 0; i < n; ++i)
    {
        damp += dampStep;
        const F4 g = gs[i], x = in[i];
        // bp (1 + g (damp + 1 + g)) - g Vs tanh(bp / Vs) = s1 + g (x - s2)
        const F4 linear = one + g * (damp + one + g);
        const F4 target = s1 + g * (x - s2);
        for (int iteration = 0; iteration < Iterations; ++iteration)
        {
            const F4 t = tanh(bp * ivs);
            const F4 slope = g * (one - t * t);
            bp = (target + g * vs * t - slope * bp) / (linear - slope);
        }
        const F4 lp = s2 + g * bp;
        const F4 hp = x - damp * bp - (bp - vs * tanh(bp * ivs)) - lp;
        s1 = clamp(bp + bp - s1, F4(0.0f) - limit, limit);
        s2 = clamp(lp + lp - s2, F4(0.0f) - limit, limit);
        switch (p.svfMode)
        {
            case ModeHP2: out[i] = hp; break;
            case ModeBP2: out[i] = max(damp, leastBandpass) * bp; break;
            case ModeNotch: out[i] = lp + hp; break;
            default: out[i] = lp; break;
        }
    }
    v.f[VoiceDsp::FsS1] = s1;
    v.f[VoiceDsp::FsS2] = s2;
    v.f[VoiceDsp::FsY1] = bp;
}

/** Core C. */
template <int Iterations>
void runSallenKey(const KernelParams& p, Lanes& v, int n, const F4* in, const F4* gs, F4 k, F4 kStep, F4* out)
{
    F4 s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], d = v.f[VoiceDsp::FsY1];
    const F4 vs(p.vs), ivs(1.0f / p.vs), one(1.0f), limit(stateLimit);
    for (int i = 0; i < n; ++i)
    {
        k += kStep;
        const F4 g = gs[i];
        const F4 h = one + g;
        // d = y1 - y2: h (h d + s2) - g K Vs tanh(d / Vs) = s1 + g x
        const F4 target = s1 + g * in[i] - h * s2;
        const F4 gk = g * k;
        for (int iteration = 0; iteration < Iterations; ++iteration)
        {
            const F4 t = tanh(d * ivs);
            const F4 slope = gk * (one - t * t);
            d = (target + gk * vs * t - slope * d) / (h * h - slope);
        }
        const F4 y2 = s2 + g * d;
        const F4 y1 = y2 + d;
        s1 = clamp(y1 + y1 - s1, F4(0.0f) - limit, limit);
        s2 = clamp(y2 + y2 - s2, F4(0.0f) - limit, limit);
        out[i] = y2;
    }
    v.f[VoiceDsp::FsS1] = s1;
    v.f[VoiceDsp::FsS2] = s2;
    v.f[VoiceDsp::FsY1] = d;
}

/** Output of the filters that clip (R-E9): a little second harmonic and a smooth bend that starts at 0.72 of the
    clipping level and ends flat at that level. The DC that comes with the second harmonic is taken out again. */
void runOutputStage(const KernelParams& p, Lanes& v, int n, F4* x)
{
    constexpr float kneeAt = 0.72f, square = 0.0028f;
    const F4 knee(kneeAt * p.clip), width(2.0f * (1.0f - kneeAt) * p.clip), perWidth(0.5f / ((1.0f - kneeAt) * p.clip));
    const F4 curve(square / p.clip), a(p.filterDcCoefficient), zero(0.0f), one(1.0f), half(0.5f);
    const I4 signBit(0x80000000u);
    F4 dc = v.f[VoiceDsp::FsOutputDc];
    for (int i = 0; i < n; ++i)
    {
        const F4 in = x[i] + curve * x[i] * x[i];
        const F4 size = abs(in);
        // Slope 1 - 3 t^2 + 2 t^3 across the bend
        const F4 t = clamp((size - knee) * perWidth, zero, one);
        const F4 bent = min(size, knee) + width * t * (one - t * t * (one - half * t));
        const F4 y = asFloat(asInt(bent) | (asInt(in) & signBit));
        const F4 d = (y - dc) * a;
        const F4 low = d + dc;
        dc = low + d;
        x[i] = y - low;
    }
    v.f[VoiceDsp::FsOutputDc] = dc;
}

template <int Iterations>
void runFilter(const KernelParams& p, Lanes& v, int n, const F4* in, const F4* g, F4 k, F4 kStep, F4* out)
{
    switch (p.core)
    {
        case FilterCore::Ota:
            if (p.threeSections)
                runShortCascade<Iterations>(p, v, n, in, g, k, kStep, out);
            else if (p.averaged)
                runCascade<Iterations, false, true>(p, v, n, in, g, k, kStep, out);
            else
                runCascade<Iterations, false>(p, v, n, in, g, k, kStep, out);
            break;
        case FilterCore::Ladder: runCascade<Iterations, true>(p, v, n, in, g, k, kStep, out); break;
        case FilterCore::Svf: runSvf<Iterations>(p, v, n, in, g, k, kStep, out); break;
        case FilterCore::SallenKey: runSallenKey<Iterations>(p, v, n, in, g, k, kStep, out); break;
    }
    if (p.clip > 0)
        runOutputStage(p, v, n, out);
}

/** Runs `stage(in, out)` with 2 n samples between the n samples of `in` and `out`. */
template <typename Stage>
void atTwiceTheRate(Lanes& v, int upState, int downState, const F4* in, int n, F4* out, const Stage& stage)
{
    F4 low[numUpStates + maxStepSamples], up[2 * maxStepSamples], high[numDownStates + 2 * maxStepSamples];
    std::copy_n(v.f + upState, numUpStates, low);
    std::copy_n(in, n, low + numUpStates);
    doubleRate(low, n, up);
    std::copy_n(low + n, numUpStates, v.f + upState);
    std::copy_n(v.f + downState, numDownStates, high);
    stage(up, high + numDownStates);
    halveRate(high, n, out);
    std::copy_n(high + 2 * n, numDownStates, v.f + downState);
}

void tap(const KernelGroup& group, float* KernelProbe::*member, const F4* data, int n)
{
    for (int l = 0; l < KernelGroup::size; ++l)
        if (auto* probe = group.probe[l]; probe != nullptr && probe->*member != nullptr)
            for (int i = 0; i < n; ++i)
            {
                float lane[4];
                data[i].store(lane);
                (probe->*member)[i] = lane[l];
            }
}

} // namespace

void renderGroup(const KernelParams& p, const KernelGroup& group, float* bus)
{
    const int n = p.numSamples;
    Lanes v;
    v.load(group);

    F4 value[numChannelSlots], step[numChannelSlots];
    gather([&](int l) { return group.start[l]->data(); }, numChannels, value);
    gather([&](int l) { return group.end[l]->data(); }, numChannels, step);
    const F4 perSample(1.0f / static_cast<float>(n));
    for (int c = 0; c < numChannels; ++c)
        step[c] = (step[c] - value[c]) * perSample;

    alignas(16) F4 mix[maxStepSamples];
    F4 g[maxStepSamples], gHighpass[maxStepSamples]; // coefficients of both filters per sample
    F4 sine[maxStepSamples];
    F4 noiseMix[maxStepSamples]; // joins behind the clipping of the mixer
    const bool mixerClips = p.mixerLimit > 0, doubled = p.filterRate == 2;
    const bool cutoffMoves = p.xmodOn && p.xmodFilter;
    const bool highpassMoves = cutoffMoves && p.linkXmod && p.highpass != KernelParams::Highpass::bypass;

    // ---- Oscillators, sub, noise and mixer ---------------------------------------------------------------
    {
        alignas(16) Ring ring[4];
        for (int o = 0; o < 4; ++o)
        {
            for (int slot = 0; slot < blepTaps - 1; ++slot)
                v.f[VoiceDsp::FsBlep + (blepTaps - 1) * o + slot].store(ring[o][slot]);
            F4(0.0f).store(ring[o][blepTaps - 1]);
        }

        F4 forced(0.0f);
        I4 forcedMask(0u);
        if (group.anyProbe)
        {
            float values[4] {};
            std::uint32_t mask[4] {};
            for (int l = 0; l < 4; ++l)
                if (group.probe[l] != nullptr && group.probe[l]->forceSource)
                {
                    values[l] = group.probe[l]->forcedSource;
                    mask[l] = ~0u;
                }
            forced = F4::load(values);
            forcedMask = I4::load(mask);
        }

        const F4 one(1.0f), zero(0.0f), half(0.5f);
        F4 phaseResidue[3] = { v.f[VoiceDsp::FsResidue1], v.f[VoiceDsp::FsResidue2], v.f[VoiceDsp::FsResidue3] };
        I4 phase[3] = { v.u[VoiceDsp::UsPhase1], v.u[VoiceDsp::UsPhase2], v.u[VoiceDsp::UsPhase3] };
        I4 high[3] = { v.u[VoiceDsp::UsHigh1], v.u[VoiceDsp::UsHigh2], v.u[VoiceDsp::UsHigh3] };
        F4 dutyLast[3] = { v.f[VoiceDsp::FsDuty], v.f[VoiceDsp::FsDuty + 1], v.f[VoiceDsp::FsDuty + 2] };

        // ---- The source of the cross-modulation ----
        const int source = p.xmodSource, sourceWaves = p.waves[p.xmodSource];
        static constexpr WaveLevels fullLevels;
        std::array<Trace, 4> traces;
        // The straight line between two points of a sine lies inside its bend. With this factor on both points the
        // mean of the line is that of the sine: tan(x) / x, x being half the angle of one sample.
        const F4 halfAngle = value[ChInc1 + source] * F4(std::numbers::pi_v<float> * toCycles);
        const F4 sineLevel = one + halfAngle * halfAngle * F4(1.0f / 3.0f);
        struct SourceValue
        {
            F4 all, sine;
        };
        /** The waveforms of the source at full level, without a band limit. */
        const auto sourceAt = [&](I4 at, I4 isHigh)
        {
            const F4 saw = toFloatSigned(at ^ I4(0x80000000u)) * F4(toHalfCycles);
            SourceValue w { (sourceWaves & WaveSaw) != 0 ? saw : F4(0.0f), F4(0.0f) };
            if ((sourceWaves & WavePulse) != 0)
                w.all += select(isHigh, F4(1.0f), F4(-1.0f));
            if ((sourceWaves & WaveTri) != 0)
                w.all += F4(1.0f) - F4(2.0f) * abs(saw);
            if ((sourceWaves & WaveSine) != 0)
            {
                w.sine = sineLevel * sinPi(F4(0.5f) - abs(saw));
                w.all += w.sine;
            }
            return w;
        };
        // Its course during the sample before: from `sourceFrom` to `sourceTo`, above that line by `sourceBow`, and in
        // the lanes of `jumps` through `courses`.
        SourceValue sourceNow { zero, zero };
        F4 sourceFrom = v.f[VoiceDsp::FsXmodFrom], sourceTo = v.f[VoiceDsp::FsXmodTo],
           sourceBow = v.f[VoiceDsp::FsXmodBow];
        std::array<ModulationCourse, 4> courses;
        int jumps = 0;
        CutoffModulator cutoff(p.logFcMin, p.logFcMax), highpassCutoff(p.logFhMin, p.logFhMax);
        F4 logFc = value[ChLogFc], logFh = value[ChLogFh];
        if (p.xmodOn)
        {
            alignas(16) std::uint32_t none[4] {}; // a voice that has just started
            for (int l = 0; l < 4; ++l)
            {
                const auto& course = group.voice[l]->course;
                if (course.count == 0)
                    none[l] = ~0u;
                if (course.count > 1)
                {
                    courses[static_cast<size_t>(l)] = course;
                    jumps |= 1 << l;
                }
            }
            sourceNow = sourceAt(phase[source], high[source]);
            sourceFrom = select(I4::load(none), sourceNow.all, sourceFrom);
            sourceTo = select(I4::load(none), sourceNow.all, sourceTo);
            if (cutoffMoves)
                cutoff.load(v.f + VoiceDsp::FsCutoff);
            if (highpassMoves)
                highpassCutoff.load(v.f + VoiceDsp::FsCutoffHighpass);
        }

        I4 subCount = v.u[VoiceDsp::UsSubCount];
        I4 noiseState = v.u[VoiceDsp::UsNoise];
        F4 noise = v.f[VoiceDsp::FsNoise];

        for (int i = 0; i < n; ++i)
        {
            if (p.xmodOn)
            {
                value[ChXmod] += step[ChXmod];
                if (cutoffMoves)
                {
                    const F4 depth = F4(5.0f) * value[ChXmod];
                    logFc += step[ChLogFc];
                    g[i] = cutoff.next(i, logFc, depth, sourceFrom, sourceTo, jumps, courses);
                    if (highpassMoves)
                    {
                        logFh += step[ChLogFh];
                        gHighpass[i] = highpassCutoff.next(i, logFh, depth, sourceFrom, sourceTo, jumps, courses);
                    }
                }
            }

            F4 sum = zero;
            I4 masterWrap(0u);
            float masterTime[4] {};
            for (int o = 0; o < 3; ++o)
            {
                if (!p.oscOn[o])
                    continue;

                // ---- Phase ----
                value[ChInc1 + o] += step[ChInc1 + o];
                F4 increment = value[ChInc1 + o];
                const bool pitchMoves = o < 2 && p.xmodOn && p.xmodPitch[o];
                const bool widthMoves = o < 2 && p.xmodOn && p.xmodWidth[o] && (p.waves[o] & WavePulse) != 0;
                const bool moves = pitchMoves || widthMoves;
                F4 pitch = zero, depth = zero;
                if (pitchMoves)
                {
                    value[ChPitch1 + o] += step[ChPitch1 + o];
                    value[ChXmodPitch1 + o] += step[ChXmodPitch1 + o];
                    pitch = value[ChPitch1 + o];
                    depth = p.xmodLinear ? F4(4.0f) * value[ChXmod] : value[ChXmodPitch1 + o];
                    const F4 a = depth * sourceFrom, b = depth * sourceTo, middle = half * (a + b), tracking(p.tracking[o]);
                    I4 special; // lanes in which the frequency has a corner inside the sample
                    if (p.xmodLinear)
                    {
                        const F4 ideal = exp2(min(pitch, F4(40.0f)));
                        increment = ideal / (one + tracking * ideal) * max(zero, one + middle);
                        special = min(a, b) < F4(-1.0f);
                    }
                    else
                    {
                        // The mean of 2^x along a line, as a series around its middle
                        const F4 x = F4(halfLn2) * (b - a), x2 = x * x;
                        const F4 ideal = exp2(min(pitch + middle, F4(40.0f)))
                                         * (one + x2 * (F4(1.0f / 6.0f) + x2 * F4(1.0f / 120.0f)));
                        increment = ideal / (one + tracking * ideal);
                        special = F4(log2MaxIncrement) < pitch + max(a, b);
                    }
                    const int lanes = jumps | (moveMask(special) & ~moveMask(forcedMask));
                    if (lanes != 0)
                    {
                        alignas(16) float mean[4], pitchLane[4], depthLane[4], fromLane[4], toLane[4];
                        increment.store(mean);
                        pitch.store(pitchLane);
                        depth.store(depthLane);
                        sourceFrom.store(fromLane);
                        sourceTo.store(toLane);
                        for (int l = 0; l < 4; ++l)
                        {
                            if ((lanes & (1 << l)) == 0)
                                continue;
                            const PitchModulation m { p.xmodLinear, pitchLane[l], depthLane[l], p.tracking[o] };
                            mean[l] = (jumps & (1 << l)) != 0 ? m.mean(courses[static_cast<size_t>(l)])
                                                              : m.mean(fromLane[l], toLane[l]);
                        }
                        increment = F4::load(mean);
                    }
                    increment = clamp(increment, one, F4(maxIncrement));
                }
                const F4 exact = increment + phaseResidue[o];
                const I4 advance = toIntTrunc(exact);
                phaseResidue[o] = exact - toFloatSigned(advance);
                const I4 before = phase[o];
                I4 now = before + advance;
                const I4 wrap = lessU(now, before);

                // ---- Discontinuities ----
                const int waves = p.waves[o];
                F4 duty = dutyLast[o], dutyBase = duty, dutyDepth = zero;
                I4 highNow = high[o];
                I4 edge = (waves & WaveSaw) != 0 ? wrap : I4(0u);
                if ((waves & WavePulse) != 0)
                {
                    value[ChDuty1 + o] += step[ChDuty1 + o];
                    dutyBase = duty = value[ChDuty1 + o];
                    if (widthMoves)
                    {
                        dutyDepth = F4(0.5f - p.dutyMin[o]) * value[ChXmod];
                        duty += dutyDepth * sourceTo;
                    }
                    duty = clamp(duty, F4(p.dutyMin[o]), F4(1.0f - p.dutyMin[o]));
                    // Compared with 31 bits; a duty cycle of 1 becomes 2^31, which no phase reaches.
                    const I4 threshold =
                        asInt(select(duty < one, asFloat(toIntTrunc(duty * F4(2147483648.0f))), asFloat(I4(0x80000000u))));
                    highNow = lessU(shr<1>(now), threshold);
                    edge = edge | wrap | (highNow ^ high[o]);
                }
                if ((waves & WaveTri) != 0)
                    edge = edge | (now ^ before); // the sign bit changes every half cycle

                const bool isMaster = o == 0 && (p.sync || p.subOn);
                const bool isSlave = o == 1 && p.sync;
                int edges = waves == 0 ? 0 : moveMask(edge);
                if (moves && waves != 0)
                    edges |= jumps;
                if (isMaster)
                    edges |= moveMask(wrap);
                if (isSlave)
                    edges |= moveMask(masterWrap);

                if (edges != 0)
                {
                    alignas(16) std::uint32_t beforeLane[4], nowLane[4], advanceLane[4], highLane[4], highNowLane[4],
                        wrapLane[4], syncLane[4];
                    alignas(16) float dutyOldLane[4], dutyLane[4];
                    before.store(beforeLane);
                    now.store(nowLane);
                    advance.store(advanceLane);
                    high[o].store(highLane);
                    highNow.store(highNowLane);
                    wrap.store(wrapLane);
                    masterWrap.store(syncLane);
                    dutyLast[o].store(dutyOldLane);
                    duty.store(dutyLane);
                    alignas(16) float pitchLane[4], depthLane[4], dutyBaseLane[4], dutyDepthLane[4], fromLane[4],
                        toLane[4], bowLane[4];
                    if (moves)
                    {
                        pitch.store(pitchLane);
                        depth.store(depthLane);
                        dutyBase.store(dutyBaseLane);
                        dutyDepth.store(dutyDepthLane);
                        sourceFrom.store(fromLane);
                        sourceTo.store(toLane);
                        sourceBow.store(bowLane);
                    }

                    for (int l = 0; l < 4; ++l)
                    {
                        if ((edges & (1 << l)) == 0)
                            continue;
                        const auto lane = static_cast<size_t>(l);
                        const float rate = static_cast<float>(advanceLane[l]) * toCycles;
                        const float from = static_cast<float>(beforeLane[l]) * toCycles;
                        // The end phase is taken from the wrapped integer, so that it stays exact near 1.
                        const float to = static_cast<float>(nowLane[l]) * toCycles + (wrapLane[l] != 0 ? 1.0f : 0.0f);
                        const bool isReset = isSlave && syncLane[l] != 0;
                        const float since = masterTime[l];
                        const Stretch whole { 1.0f, 0.0f, rate, rate, dutyOldLane[l], dutyLane[l] };
                        float phaseAfterReset = 0, wrapTime = 0;

                        /** Corrections of the whole sample. Returns the state of the pulse. */
                        const auto correct = [&](Ring* target, const WaveLevels& level, Trace* trace)
                        {
                            EdgeWriter writer(target, i, l, waves, level, highLane[l] != 0, trace);
                            if (moves)
                            {
                                const PitchModulation byPitch { p.xmodLinear, pitchLane[l], depthLane[l], p.tracking[o] };
                                const WidthModulation byWidth { dutyBaseLane[l], dutyDepthLane[l], p.dutyMin[o] };
                                if ((jumps & (1 << l)) == 0)
                                    setCourse(courses[lane], fromLane[l], toLane[l], bowLane[l]);
                                const ModulatedSample sample { courses[lane], pitchMoves ? &byPitch : nullptr,
                                                               widthMoves ? &byWidth : nullptr, whole };
                                if (isReset)
                                {
                                    const auto until = sample.follow(writer, from, 1.0f, since, -1);
                                    writer.reset(until.phase, since, until.rate, until.duty);
                                    phaseAfterReset = sample.follow(writer, 0.0f, since, 0.0f, -1).phase;
                                }
                                else
                                    sample.follow(writer, from, 1.0f, 0.0f, to);
                            }
                            else if (isReset)
                            {
                                const float duty1 = whole.duty1 + (whole.duty0 - whole.duty1) * since;
                                const float until = from + rate * (1.0f - since);
                                phaseAfterReset = rate * since;
                                writer.segment(from, until, { 1.0f, since, rate, rate, whole.duty0, duty1 });
                                writer.reset(until >= 1.0f ? until - 1.0f : until, since, rate, duty1);
                                writer.segment(0.0f, phaseAfterReset, { since, 0.0f, rate, rate, duty1, whole.duty1 });
                            }
                            else
                                writer.segment(from, to, whole);
                            if (!isReset && (waves & WavePulse) != 0 && writer.high != (highNowLane[l] != 0))
                            {
                                // Rounding disagreement at the very edge: follow the integer comparison.
                                writer.step(0.0f, level.pulse * (writer.high ? -2.0f : 2.0f));
                            }
                            wrapTime = writer.wrapTime;
                            return writer.high;
                        };
                        const bool highAfter = correct(&ring[o], p.levels[o], nullptr);
                        if (p.xmodOn && o == source)
                            correct(nullptr, fullLevels, &traces[lane]);

                        if (isReset)
                        {
                            nowLane[l] = static_cast<std::uint32_t>(
                                moves ? static_cast<double>(phaseAfterReset) * 4294967296.0
                                      : static_cast<double>(advanceLane[l]) * static_cast<double>(since));
                            highNowLane[l] = highAfter ? ~0u : 0u;
                            continue;
                        }
                        if (isMaster && wrapLane[l] != 0)
                            masterTime[l] = std::min(
                                0.999999f, moves ? wrapTime
                                                 : static_cast<float>(nowLane[l]) / static_cast<float>(advanceLane[l]));
                    }
                    now = I4::load(nowLane);
                    highNow = I4::load(highNowLane);
                }
                if (isMaster)
                    masterWrap = wrap;
                phase[o] = now;
                high[o] = highNow;
                dutyLast[o] = duty;

                // ---- Waveforms: each at its own level, however many are on (R-E4) ----
                F4 wave = zero;
                if (waves != 0)
                {
                    const WaveLevels& level = p.levels[o];
                    const F4 saw = toFloatSigned(now ^ I4(0x80000000u)) * F4(toHalfCycles); // 2p - 1
                    if ((waves & WaveSaw) != 0)
                        wave = F4(level.saw) * saw;
                    if ((waves & WavePulse) != 0)
                        wave += select(highNow, F4(level.pulse), F4(-level.pulse));
                    if ((waves & WaveTri) != 0)
                        wave += F4(level.tri) * (one - F4(2.0f) * abs(saw));
                    if ((waves & WaveSine) != 0)
                        wave += F4(level.sine) * sinPi(F4(0.5f) - abs(saw)); // -cos(2 pi p)
                }
                const F4 out = passRing(ring[o], i, wave);
                value[ChLevel1 + o] += step[ChLevel1 + o];
                sum += out * value[ChLevel1 + o];
                if (group.anyProbe)
                    for (int l = 0; l < 4; ++l)
                        if (group.probe[l] != nullptr && group.probe[l]->oscillator[o] != nullptr)
                        {
                            float lane[4];
                            out.store(lane);
                            group.probe[l]->oscillator[o][i] = lane[l];
                        }

                if (p.xmodOn && o == source)
                {
                    const SourceValue sourceBefore = sourceNow;
                    sourceNow = sourceAt(now, highNow);
                    sourceFrom = select(forcedMask, forced, sourceBefore.all);
                    sourceTo = select(forcedMask, forced, sourceNow.all);
                    // omega^2 / 2 times the sine
                    sourceBow = select(forcedMask, zero, halfAngle * halfAngle * (sourceBefore.sine + sourceNow.sine));
                    jumps = 0;
                    if (edges != 0)
                    {
                        alignas(16) std::uint32_t phaseLane[4], advanceLane[4];
                        alignas(16) float toLane[4], bowLane[4];
                        now.store(phaseLane);
                        advance.store(advanceLane);
                        sourceTo.store(toLane);
                        sourceBow.store(bowLane);
                        const int forcedLanes = moveMask(forcedMask);
                        for (int l = 0; l < 4; ++l)
                        {
                            Trace& trace = traces[static_cast<size_t>(l)];
                            if (trace.count != 0 && (forcedLanes & (1 << l)) == 0)
                            {
                                // Slope at the end of the sample
                                const float rate = static_cast<float>(advanceLane[l]) * toCycles;
                                const float at = static_cast<float>(phaseLane[l]) * toCycles;
                                float slope = (waves & WaveSaw) != 0 ? 2.0f * rate : 0.0f;
                                if ((waves & WaveTri) != 0)
                                    slope += (at < 0.5f ? 4.0f : -4.0f) * rate;
                                if ((waves & WaveSine) != 0)
                                    slope += twoPi * rate * std::sin(twoPi * at);
                                setCourse(courses[static_cast<size_t>(l)], trace, toLane[l], slope, bowLane[l]);
                                jumps |= 1 << l;
                            }
                            trace.count = 0;
                        }
                    }
                }
            }

            if (p.sineOn)
            {
                // From the phase that the filter gives out now
                const I4 advance = toIntTrunc(value[ChInc1]);
                const I4 late = doubled ? shl<3>(advance) + shl<1>(advance) + advance : shl<2>(advance);
                const F4 saw = toFloatSigned((phase[0] - late) ^ I4(0x80000000u)) * F4(toHalfCycles);
                sine[i] = sinPi(F4(0.5f) - abs(saw));
            }

            if (p.subOn)
            {
                const int wraps = moveMask(masterWrap);
                if (wraps != 0)
                {
                    alignas(16) std::uint32_t count[4];
                    subCount.store(count);
                    for (int l = 0; l < 4; ++l)
                        if ((wraps & (1 << l)) != 0)
                        {
                            const std::uint32_t bit = p.subTwo ? 2u : 1u;
                            const bool was = (count[l] & bit) != 0;
                            ++count[l];
                            const bool is = (count[l] & bit) != 0;
                            if (was != is)
                                addStep(ring[3], i, l, masterTime[l], is ? 2.0f : -2.0f);
                        }
                    subCount = I4::load(count);
                }
                const I4 up = p.subTwo ? shl<30>(subCount) : shl<31>(subCount);
                // sign bit set means +1
                const F4 level = asFloat((up & I4(0x80000000u)) ^ asInt(F4(-1.0f)));
                value[ChSub] += step[ChSub];
                sum += passRing(ring[3], i, level) * value[ChSub];
            }

            if (p.noiseOn)
            {
                if (i % p.oversampling == 0)
                {
                    noise = toBipolar(nextRandom(noiseState)) * F4(p.whiteGain);
                    if (p.pink)
                    {
                        // Alternating poles and zeros: y = x + (pole - zero) * s, s = x + pole * s
                        F4 x = noise * F4(p.pinkGain);
                        for (int k = 0; k < numPinkSections; ++k)
                        {
                            const auto index = static_cast<size_t>(k);
                            F4& s = v.f[VoiceDsp::FsPink + k];
                            const F4 y = x + F4(p.pinkPole[index] - p.pinkZero[index]) * s;
                            s = x + F4(p.pinkPole[index]) * s;
                            x = y;
                        }
                        noise = x;
                    }
                }
                value[ChNoise] += step[ChNoise];
                if (mixerClips)
                    noiseMix[i] = noise * value[ChNoise];
                else
                    sum += noise * value[ChNoise];
            }

            mix[i] = sum;
        }

        for (int o = 0; o < 4; ++o)
            for (int slot = 0; slot < blepTaps - 1; ++slot)
                v.f[VoiceDsp::FsBlep + (blepTaps - 1) * o + slot] = F4::load(ring[o][(n + slot) & ringMask]);
        for (int o = 0; o < 3; ++o)
        {
            v.f[VoiceDsp::FsResidue1 + o] = phaseResidue[o];
            v.u[VoiceDsp::UsPhase1 + o] = phase[o];
            v.u[VoiceDsp::UsHigh1 + o] = high[o];
            v.f[VoiceDsp::FsDuty + o] = dutyLast[o];
        }
        v.f[VoiceDsp::FsXmodFrom] = sourceFrom;
        v.f[VoiceDsp::FsXmodTo] = sourceTo;
        v.f[VoiceDsp::FsXmodBow] = sourceBow;
        for (int l = 0; l < 4; ++l)
        {
            auto& course = group.voice[l]->course;
            if (p.xmodOn && (jumps & (1 << l)) != 0)
                course = courses[static_cast<size_t>(l)];
            else
                course.count = p.xmodOn ? 1 : 0;
        }
        if (cutoffMoves)
            cutoff.store(v.f + VoiceDsp::FsCutoff, n);
        if (highpassMoves)
            highpassCutoff.store(v.f + VoiceDsp::FsCutoffHighpass, n);
        v.u[VoiceDsp::UsSubCount] = subCount;
        v.u[VoiceDsp::UsNoise] = noiseState;
        v.f[VoiceDsp::FsNoise] = noise;
    }

    // ---- DC blocker ---------------------------------------------------------------------------------------
    {
        F4 dc = v.f[VoiceDsp::FsDc];
        const F4 a(p.dcCoefficient);
        for (int i = 0; i < n; ++i)
        {
            // trapezoidal one-pole low-pass subtracted from the input
            const F4 d = (mix[i] - dc) * a;
            const F4 low = d + dc;
            dc = low + d;
            mix[i] = mix[i] - low;
        }
        v.f[VoiceDsp::FsDc] = dc;
    }
    if (mixerClips)
    {
        runBandLimit(p.bandG, v, VoiceDsp::FsClipBand, mix, n);
        const Clip clip(p.mixerLimit);
        if (doubled)
            atTwiceTheRate(v, VoiceDsp::FsClipUp, VoiceDsp::FsClipDown, mix, n, mix,
                           [&](const F4* in, F4* clipped)
                           { runSaturation(clip, v, VoiceDsp::FsClip, in, 2 * n, clipped); });
        else
            runSaturation(clip, v, VoiceDsp::FsClip, mix, n, mix);
        if (p.noiseOn)
            for (int i = 0; i < n; ++i)
                mix[i] += noiseMix[i];
    }
    if (group.anyProbe)
    {
        for (int l = 0; l < 4; ++l)
            if (group.probe[l] != nullptr && group.probe[l]->inject != nullptr)
                for (int i = 0; i < n; ++i)
                {
                    float lane[4];
                    mix[i].store(lane);
                    lane[l] = group.probe[l]->inject[i];
                    mix[i] = F4::load(lane);
                }
        tap(group, &KernelProbe::mixer, mix, n);
    }

    // ---- High-pass -------------------------------------------------------------------------------------------
    if (p.highpass != KernelParams::Highpass::bypass)
    {
        if (!highpassMoves)
        {
            F4 now = value[ChHpfG];
            for (int i = 0; i < n; ++i)
                gHighpass[i] = now += step[ChHpfG];
            CutoffModulator::rest(v.f + VoiceDsp::FsCutoffHighpass, now);
        }

        const F4 one(1.0f);
        if (p.highpass == KernelParams::Highpass::slope6)
        {
            F4 s = v.f[VoiceDsp::FsHpf1];
            for (int i = 0; i < n; ++i)
            {
                const F4 d = (mix[i] - s) * gHighpass[i] / (one + gHighpass[i]);
                const F4 low = d + s;
                s = low + d;
                mix[i] = mix[i] - low;
            }
            v.f[VoiceDsp::FsHpf1] = s;
        }
        else
        {
            F4 s1 = v.f[VoiceDsp::FsHpf1], s2 = v.f[VoiceDsp::FsHpf2], damp = value[ChHpfDamp];
            for (int i = 0; i < n; ++i)
            {
                damp += step[ChHpfDamp];
                const F4 hp = (mix[i] - (damp + gHighpass[i]) * s1 - s2) / (one + gHighpass[i] * (damp + gHighpass[i]));
                const F4 v1 = gHighpass[i] * hp;
                const F4 band = v1 + s1;
                s1 = band + v1;
                const F4 v2 = gHighpass[i] * band;
                s2 = v2 + v2 + s2;
                mix[i] = hp;
            }
            v.f[VoiceDsp::FsHpf1] = s1;
            v.f[VoiceDsp::FsHpf2] = s2;
        }
    }
    if (group.anyProbe)
        tap(group, &KernelProbe::highpass, mix, n);

    // ---- Main filter -------------------------------------------------------------------------------------------
    if (!cutoffMoves)
    {
        F4 now = value[ChG];
        for (int i = 0; i < n; ++i)
            g[i] = now += step[ChG];
        CutoffModulator::rest(v.f + VoiceDsp::FsCutoff, now);
    }
    runBandLimit(p.bandG, v, VoiceDsp::FsBand, mix, n);
    {
        I4 floorState = v.u[VoiceDsp::UsFloor];
        for (int i = 0; i < n; ++i)
            mix[i] += toBipolar(nextRandom(floorState)) * F4(noiseFloor);
        v.u[VoiceDsp::UsFloor] = floorState;
    }
    F4 out[maxStepSamples];
    if (doubled)
    {
        F4 gDoubled[maxStepSamples], before = v.f[VoiceDsp::FsLastG];
        for (int i = 0; i < n; ++i)
        {
            gDoubled[2 * i] = F4(0.5f) * (before + g[i]);
            gDoubled[2 * i + 1] = before = g[i];
        }
        v.f[VoiceDsp::FsLastG] = before;
        F4 highest = gDoubled[0];
        for (int i = 0; i < n; ++i)
            highest = max(highest, g[i]);
        atTwiceTheRate(v, VoiceDsp::FsUp, VoiceDsp::FsDown, mix, n, out,
                       [&](const F4* in, F4* filtered)
                       {
                           const F4 kStep = F4(0.5f) * step[ChRes];
                           if (moveMask(F4(oneIterationUpTo) < highest) == 0)
                               runFilter<1>(p, v, 2 * n, in, gDoubled, value[ChRes], kStep, filtered);
                           else
                               runFilter<2>(p, v, 2 * n, in, gDoubled, value[ChRes], kStep, filtered);
                       });
    }
    else
        runFilter<2>(p, v, n, mix, g, value[ChRes], step[ChRes], out);
    if (group.anyProbe)
        tap(group, &KernelProbe::filter, out, n);

    // ---- Amplifier and pan ----------------------------------------------------------------------------------------
    if (p.ampVs > 0)
    {
        // The envelope is the current of this amplifier, so its overdrive depends on the filter output only.
        const F4 scale(1.0f / p.ampVs), most(p.ampPeak);
        runSaturation([&](F4 x) { return most * tanh(x * scale); }, v, VoiceDsp::FsAmp, out, n, out);
    }
    if (p.sineOn)
    {
        F4 gain = value[ChSine];
        for (int i = 0; i < n; ++i)
        {
            gain += step[ChSine];
            out[i] += sine[i] * gain;
        }
    }
    F4 left = value[ChLeft], right = value[ChRight];
    for (int i = 0; i < n; ++i)
    {
        left += step[ChLeft];
        right += step[ChRight];
        bus[2 * i] += simd::sum(out[i] * left);
        bus[2 * i + 1] += simd::sum(out[i] * right);
    }
    if (group.anyProbe)
    {
        // Before pan: the amplifier gain is the root of the sum of squares of the pan gains.
        F4 l = value[ChLeft], r = value[ChRight];
        F4 voice[maxStepSamples];
        for (int i = 0; i < n; ++i)
        {
            l += step[ChLeft];
            r += step[ChRight];
            float a[4], b[4], c[4];
            l.store(a);
            r.store(b);
            for (int k = 0; k < 4; ++k)
                c[k] = std::sqrt(a[k] * a[k] + b[k] * b[k]);
            voice[i] = out[i] * F4::load(c);
        }
        tap(group, &KernelProbe::voice, voice, n);
    }

    v.store(group);
}

} // namespace polysub
