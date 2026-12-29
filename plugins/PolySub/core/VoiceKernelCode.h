// The voice kernel, included once per instruction set by VoiceKernel.cpp and VoiceKernelAvx2.cpp. POLYSUB_RENDER_GROUP is
// the name of its entry.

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

/** Moves `n` values (rounded up to a multiple of 4) of all voices into lanes. */
template <typename Get>
void gather(const Get& get, int n, Floats* out)
{
    for (int k = 0; k < n; k += 4)
        loadColumns([&](int l) { return get(l) + k; }, out + k);
}

struct Lanes
{
    Floats f[VoiceDsp::numFloatState];
    Ints u[VoiceDsp::numIntState];

    void load(const KernelGroup& g)
    {
        gather([&](int l) { return g.voice[l]->f; }, VoiceDsp::numFloatRaw, f);
        for (int k = 0; k < VoiceDsp::numIntRaw; ++k)
        {
            std::uint32_t lane[lanes];
            for (int l = 0; l < lanes; ++l)
                lane[l] = g.voice[l]->u[k];
            u[k] = Ints::load(lane);
        }
    }
    void store(const KernelGroup& g) const
    {
        for (int k = 0; k < VoiceDsp::numFloatRaw; k += 4)
            storeColumns(f + k, [&](int l) { return g.voice[l]->f + k; });
        for (int k = 0; k < VoiceDsp::numIntRaw; ++k)
        {
            std::uint32_t lane[lanes];
            u[k].store(lane);
            for (int l = 0; l < lanes; ++l)
                g.voice[l]->u[k] = lane[l];
        }
    }
};

// ---- Filters --------------------------------------------------------------------------------------------------

Ints nextRandom(Ints& state)
{
    state = state ^ shl<13>(state);
    state = state ^ shr<17>(state);
    state = state ^ shl<5>(state);
    return state;
}
/** Uniform -1..1 */
Floats toBipolar(Ints r) { return toFloatSigned(r ^ Ints(0x80000000u)) * Floats(toHalfCycles); }

/** Low-pass in front of Core A: passes 20 kHz within 0.05 dB, 60 dB down from 28 kHz at
    fo = 96 kHz. The saturation turns
    everything it is fed into new overtones; what lies above the hearing range would fold back into it. An
    elliptic filter of the sixth order, frequencies relative to the edge of the pass band. */
void runBandLimit(float edge, Lanes& v, int state, Floats* x, int n)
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
        Floats s1 = v.f[state + 2 * k], s2 = v.f[state + 2 * k + 1];
        const float gain = edge * sections[k].frequency;
        const Floats g(gain), a(sections[k].damping + gain), high(sections[k].highShare);
        const Floats h(1.0f / (1.0f + gain * (sections[k].damping + gain)));
        for (int i = 0; i < n; ++i)
        {
            const Floats hp = (x[i] - a * s1 - s2) * h;
            const Floats v1 = g * hp, bp = v1 + s1;
            s1 = bp + v1;
            const Floats v2 = g * bp, lp = v2 + s2;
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
void runSaturation(const Curve& curve, Lanes& v, int state, const Floats* in, int n, Floats* out)
{
    Floats before = v.f[state], y = v.f[state + 1];
    const Floats half(0.5f), offset(0.387298335f), outer(5.0f / 12.0f), middle(2.0f / 3.0f), back(0.5f);
    for (int i = 0; i < n; ++i)
    {
        const Floats centre = half * (in[i] + before), reach = offset * (in[i] - before);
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
    Floats knee, width, perWidth;
    explicit Clip(float limit) : knee(0.8f * limit), width(0.4f * limit), perWidth(1.0f / (0.4f * limit)) {}
    Floats operator()(Floats x) const
    {
        const Floats a = abs(x), one(1.0f);
        const Floats s = clamp((a - knee) * perWidth, Floats(0.0f), one);
        const Floats y = min(a, knee) + width * s * (one - s * s * (one - Floats(0.5f) * s));
        return asFloat(asInt(y) | (asInt(x) & Ints(0x80000000u)));
    }
};

constexpr float stateLimit = 64.0f;
/** The filter at twice the rate moves so little from sample to sample that one Newton step is enough. Above this g,
    15 kHz at 192 kHz, a second one keeps a filter near the edge of oscillation from whistling. */
constexpr float oneStepUpTo = 0.25f, oneStepUpToLog2 = -3.68077f; // log2(atan(0.25) / pi)
/** How much feedback Core A may have to get along with less at every g. Four sections oscillate at 4. With one step the
    levels of the highest overtones change by less than 0.5 dB, with the correction they stay, and so does the
    aliasing. */
constexpr float oneStepUpToFeedback = 2.0f, correctedUpToFeedback = 3.0f;
/** Uniform noise of this amplitude has an RMS of 1e-5. */
constexpr float noiseFloor = 1.7320508e-5f;

/** How Core A solves its loop for one sample. */
enum class Solver
{
    OneStep,   ///< one Newton step from a start in the direction of the last sample
    Corrected, ///< the same, followed by a second step that uses the slopes and the hyperbolic tangents of the first
    TwoSteps   ///< two full steps from the last sample
};

/** What tanh(x + d) has more than its tangent at x, for t = tanh(x) and slope = 1 - t^2. */
inline Floats beyondTangent(Floats t, Floats slope, Floats d)
{
    const Floats x = clamp(d, Floats(-1.0f), Floats(1.0f));
    return slope * x * x * ((t * t - Floats(1.0f / 3.0f)) * x - t);
}

/** Core A. Zero-delay feedback with trapezoidal integrators; Newton steps on the whole loop.
    `Averaged` (OTA form without asymmetry only): the feedback drives the first section far into its saturation,
    and the overtones of that fold back onto the tone of a self-oscillating filter. The section then takes the mean
    of its current while its voltage moves in a straight line from sample to sample (Gauss, three points) instead of
    the mean of the two ends. For small signals both are the same. */
template <Solver How, bool Ladder, bool Averaged = false>
void runCascade(const KernelParams& p, Lanes& v, int n, const Floats* in, const Floats* gs, Floats k, Floats kStep, Floats* out)
{
    Floats s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], s3 = v.f[VoiceDsp::FsS3], s4 = v.f[VoiceDsp::FsS4];
    Floats y1 = v.f[VoiceDsp::FsY1], y2 = v.f[VoiceDsp::FsY2], y3 = v.f[VoiceDsp::FsY3], y4 = v.f[VoiceDsp::FsY4];
    const Floats vs(p.vs), ivs(1.0f / p.vs), vf(p.vf), ivf(1.0f / p.vf), one(1.0f), comp(p.compensation);
    const Floats a0(p.weights[0]), a1(p.weights[1]), a2(p.weights[2]), a3(p.weights[3]), a4(p.weights[4]);
    const Floats limit(stateLimit);
    static_assert(!(Ladder && Averaged));
    // The averaged form: points on the line, and their weights times 2
    constexpr float first = 0.112701665f, last = 1.0f - first, outer = 5.0f / 9.0f, middle = 8.0f / 9.0f;
    Floats across = v.f[VoiceDsp::FsD1], gBefore = v.f[VoiceDsp::FsG1];
    // Asymmetric cells: tanh(z + bias) - tanh(bias). The constant parts are added to the states and to u.
    const Floats biasS(p.biasS), biasF(p.biasF), restS(p.vs * std::tanh(p.biasS)), restF(p.vf * std::tanh(p.biasF));

    Floats before1 = v.f[VoiceDsp::FsBefore1], before2 = v.f[VoiceDsp::FsBefore2], before3 = v.f[VoiceDsp::FsBefore3],
       before4 = v.f[VoiceDsp::FsBefore4];
    for (int i = 0; i < n; ++i)
    {
        k += kStep;
        const Floats g = gs[i];
        const Floats u = (one + comp * k) * in[i] + k * restF;
        const Floats idle = g * restS;
        const Floats e1 = s1 - idle, e2 = s2 - idle, e3 = s3 - idle, e4 = s4 - idle;
        const Floats start = y1, gMean = Floats(0.5f) * (gBefore + g); // the mean g of the averaged form
        Floats y0;
        const Floats last1 = y1, last2 = y2, last3 = y3, last4 = y4;
        if constexpr (How != Solver::TwoSteps)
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

        for (int iteration = 0; iteration < (How == Solver::TwoSteps ? 2 : 1); ++iteration)
        {
            const Floats tf = tanh(y4 * ivf + biasF);
            const Floats df = one - tf * tf;
            const Floats fb = vf * tf;
            y0 = u - k * fb;

            Floats slope1, slope2, slope3, slope4; // g * derivative of the section current for its own output
            Floats b1, b2, b3, b4;                 // constant part of each section
            Floats drive1, drive2, drive3, drive4; // g * derivative for the section's input
            Floats ta, tb, tc, t0, t1, t2, t3, t4;
            if constexpr (Ladder)
            {
                t0 = tanh(y0 * ivs);
                t1 = tanh(y1 * ivs);
                t2 = tanh(y2 * ivs);
                t3 = tanh(y3 * ivs);
                t4 = tanh(y4 * ivs);
                drive1 = g * (one - t0 * t0);
                slope1 = drive2 = g * (one - t1 * t1);
                slope2 = drive3 = g * (one - t2 * t2);
                slope3 = drive4 = g * (one - t3 * t3);
                slope4 = g * (one - t4 * t4);
                const Floats gvs = g * vs;
                b1 = s1 + gvs * (t0 - t1) - drive1 * y0 + slope1 * y1;
                b2 = s2 + gvs * (t1 - t2) - drive2 * y1 + slope2 * y2;
                b3 = s3 + gvs * (t2 - t3) - drive3 * y2 + slope3 * y3;
                b4 = s4 + gvs * (t3 - t4) - drive4 * y3 + slope4 * y4;
            }
            else
            {
                const Floats d1 = y0 - y1, d2 = y1 - y2, d3 = y2 - y3, d4 = y3 - y4;
                t2 = tanh(d2 * ivs + biasS);
                t3 = tanh(d3 * ivs + biasS);
                t4 = tanh(d4 * ivs + biasS);
                const Floats gvs = g * vs;
                if constexpr (Averaged)
                {
                    const Floats path = d1 - across;
                    ta = tanh((across + Floats(first) * path) * ivs);
                    tb = tanh((across + Floats(0.5f) * path) * ivs);
                    tc = tanh((across + Floats(last) * path) * ivs);
                    slope1 = gMean
                             * (Floats(first * outer) * (one - ta * ta) + Floats(0.5f * middle) * (one - tb * tb)
                                + Floats(last * outer) * (one - tc * tc));
                    b1 = start + gMean * vs * (Floats(outer) * (ta + tc) + Floats(middle) * tb) - slope1 * d1;
                }
                else
                {
                    t1 = tanh(d1 * ivs + biasS);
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
            const Floats q1 = one + slope1, q2 = one + slope2, q3 = one + slope3, q4 = one + slope4;
            const Floats q12 = q1 * q2, q34 = q3 * q4;
            const Floats inv = one / (q12 * q34);
            const Floats r1 = inv * q34 * q2, r2 = inv * q34 * q1, r3 = inv * q12 * q4, r4 = inv * q12 * q3;
            const Floats A1 = drive1 * r1, A2 = drive2 * r2, A3 = drive3 * r3, A4 = drive4 * r4;
            const Floats B1 = b1 * r1, B2 = b2 * r2, B3 = b3 * r3, B4 = b4 * r4;
            const Floats loop = A1 * A2 * A3 * A4;
            const Floats rest = ((B1 * A2 + B2) * A3 + B3) * A4 + B4;
            const Floats offset = u - k * (fb - df * y4);
            const Floats old0 = y0, old1 = y1, old2 = y2, old3 = y3, old4 = y4;
            if constexpr (How != Solver::Corrected)
                y4 = (loop * offset + rest) / (one + loop * k * df);
            const Floats perLoop = How == Solver::Corrected ? one / (one + loop * k * df) : one;
            if constexpr (How == Solver::Corrected)
                y4 = (loop * offset + rest) * perLoop;
            y0 = offset - k * df * y4;
            y1 = A1 * y0 + B1;
            y2 = A2 * y1 + B2;
            y3 = A3 * y2 + B3;
            if constexpr (How == Solver::Corrected)
            {
                // The step was exact but for the bend of the hyperbolic tangents. That adds to the constant parts, and
                // the outputs follow through the same linear equations.
                const Floats m0 = (y0 - old0) * ivs, m1 = (y1 - old1) * ivs, m2 = (y2 - old2) * ivs,
                             m3 = (y3 - old3) * ivs, m4 = (y4 - old4) * ivs;
                Floats c1, c2, c3, c4;
                if constexpr (Ladder)
                {
                    const Floats gvs = g * vs;
                    const Floats x0 = beyondTangent(t0, one - t0 * t0, m0), x1 = beyondTangent(t1, one - t1 * t1, m1),
                                 x2 = beyondTangent(t2, one - t2 * t2, m2), x3 = beyondTangent(t3, one - t3 * t3, m3),
                                 x4 = beyondTangent(t4, one - t4 * t4, m4);
                    c1 = gvs * (x0 - x1);
                    c2 = gvs * (x1 - x2);
                    c3 = gvs * (x2 - x3);
                    c4 = gvs * (x3 - x4);
                }
                else
                {
                    if constexpr (Averaged)
                    {
                        const Floats m = m0 - m1;
                        c1 = gMean * vs
                             * (Floats(outer) * (beyondTangent(ta, one - ta * ta, Floats(first) * m) + beyondTangent(tc, one - tc * tc, Floats(last) * m))
                                + Floats(middle) * beyondTangent(tb, one - tb * tb, Floats(0.5f) * m));
                    }
                    else
                        c1 = vs * beyondTangent(t1, slope1, m0 - m1);
                    c2 = vs * beyondTangent(t2, slope2, m1 - m2);
                    c3 = vs * beyondTangent(t3, slope3, m2 - m3);
                    c4 = vs * beyondTangent(t4, slope4, m3 - m4);
                }
                const Floats C1 = c1 * r1, C2 = c2 * r2, C3 = c3 * r3, C4 = c4 * r4;
                const Floats more = Floats(0.0f) - k * vf * beyondTangent(tf, df, (y4 - old4) * ivf);
                const Floats z4 = (loop * more + ((C1 * A2 + C2) * A3 + C3) * A4 + C4) * perLoop;
                const Floats z0 = more - k * df * z4, z1 = A1 * z0 + C1, z2 = A2 * z1 + C2;
                y0 = y0 + z0;
                y1 = y1 + z1;
                y2 = y2 + z2;
                y3 = y3 + A3 * z2 + C3;
                y4 = y4 + z4;
            }
        }

        // The current of a section cannot exceed its saturation, whatever the iteration has left over.
        const Floats range = g * vs * Floats(Ladder ? 2.0f : 1.0f);
        const Floats least = Floats(0.0f) - range - idle, most = range - idle;
        const Floats c2 = clamp(y2 - s2, least, most), c3 = clamp(y3 - s3, least, most),
                 c4 = clamp(y4 - s4, least, most);
        if constexpr (Averaged)
        {
            // The current of the whole sample, twice that of one end
            const Floats whole = Floats(2.0f) * gMean * vs;
            y1 = clamp(start + clamp(y1 - start, Floats(0.0f) - whole, whole), Floats(0.0f) - limit, limit);
        }
        else
        {
            const Floats c1 = clamp(y1 - s1, least, most);
            y1 = s1 + c1;
            s1 = clamp(y1 + c1, Floats(0.0f) - limit, limit);
        }
        across = y0 - y1;
        gBefore = g;
        y2 = s2 + c2;
        y3 = s3 + c3;
        y4 = s4 + c4;
        s2 = clamp(y2 + c2, Floats(0.0f) - limit, limit);
        s3 = clamp(y3 + c3, Floats(0.0f) - limit, limit);
        s4 = clamp(y4 + c4, Floats(0.0f) - limit, limit);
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
void runShortCascade(const KernelParams& p, Lanes& v, int n, const Floats* in, const Floats* gs, Floats k, Floats kStep, Floats* out)
{
    Floats s2 = v.f[VoiceDsp::FsS2], s3 = v.f[VoiceDsp::FsS3], s4 = v.f[VoiceDsp::FsS4];
    Floats y1 = v.f[VoiceDsp::FsY1], y2 = v.f[VoiceDsp::FsY2], y3 = v.f[VoiceDsp::FsY3], y4 = v.f[VoiceDsp::FsY4];
    const Floats vs(p.vs), ivs(1.0f / p.vs), vf(p.vf), ivf(1.0f / p.vf), one(1.0f), comp(p.compensation);
    const Floats a0(p.weights[0]), a1(p.weights[1]), a2(p.weights[2]), a3(p.weights[3]);
    const Floats limit(stateLimit), minusLimit(-stateLimit);

    for (int i = 0; i < n; ++i)
    {
        k += kStep;
        const Floats g = gs[i], gvs = g * vs;
        const Floats u = (one + comp * k) * in[i];

        for (int iteration = 0; iteration < Iterations; ++iteration)
        {
            const Floats tf = tanh(y4 * ivf);
            const Floats df = one - tf * tf;
            y1 = u - k * vf * tf;

            const Floats d2 = y1 - y2, d3 = y2 - y3, d4 = y3 - y4;
            const Floats t2 = tanh(d2 * ivs), t3 = tanh(d3 * ivs), t4 = tanh(d4 * ivs);
            const Floats slope2 = g * (one - t2 * t2), slope3 = g * (one - t3 * t3), slope4 = g * (one - t4 * t4);

            // y_i = (slope_i * y_(i-1) + b_i) / (1 + slope_i), and y1 = u - k (Vf tf + df (y4 - y4 old))
            const Floats q2 = one + slope2, q3 = one + slope3, q4 = one + slope4;
            const Floats inv = one / (q2 * q3 * q4);
            const Floats r2 = inv * q3 * q4, r3 = inv * q2 * q4, r4 = inv * q2 * q3;
            const Floats A2 = slope2 * r2, A3 = slope3 * r3, A4 = slope4 * r4;
            const Floats B2 = (s2 + gvs * t2 - slope2 * d2) * r2;
            const Floats B3 = (s3 + gvs * t3 - slope3 * d3) * r3;
            const Floats B4 = (s4 + gvs * t4 - slope4 * d4) * r4;
            const Floats loop = A2 * A3 * A4;
            const Floats rest = (B2 * A3 + B3) * A4 + B4;
            const Floats offset = y1 + k * df * y4;
            y4 = (loop * offset + rest) / (one + loop * k * df);
            y1 = offset - k * df * y4;
            y2 = A2 * y1 + B2;
            y3 = A3 * y2 + B3;
        }

        // As above: no section current beyond its saturation.
        const Floats least = Floats(0.0f) - gvs;
        const Floats c2 = clamp(y2 - s2, least, gvs), c3 = clamp(y3 - s3, least, gvs),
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
    v.f[VoiceDsp::FsD1] = Floats(0.0f);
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
void runSvf(const KernelParams& p, Lanes& v, int n, const Floats* in, const Floats* gs, Floats damp, Floats dampStep, Floats* out)
{
    Floats s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], bp = v.f[VoiceDsp::FsY1];
    const Floats vs(p.vs), ivs(1.0f / p.vs), one(1.0f), limit(stateLimit);
    const Floats leastBandpass(static_cast<float>(1.0 / bandpassQ));
    for (int i = 0; i < n; ++i)
    {
        damp += dampStep;
        const Floats g = gs[i], x = in[i];
        // bp (1 + g (damp + 1 + g)) - g Vs tanh(bp / Vs) = s1 + g (x - s2)
        const Floats linear = one + g * (damp + one + g);
        const Floats target = s1 + g * (x - s2);
        for (int iteration = 0; iteration < Iterations; ++iteration)
        {
            const Floats t = tanh(bp * ivs);
            const Floats slope = g * (one - t * t);
            bp = (target + g * vs * t - slope * bp) / (linear - slope);
        }
        const Floats lp = s2 + g * bp;
        const Floats hp = x - damp * bp - (bp - vs * tanh(bp * ivs)) - lp;
        s1 = clamp(bp + bp - s1, Floats(0.0f) - limit, limit);
        s2 = clamp(lp + lp - s2, Floats(0.0f) - limit, limit);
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
void runSallenKey(const KernelParams& p, Lanes& v, int n, const Floats* in, const Floats* gs, Floats k, Floats kStep, Floats* out)
{
    Floats s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], d = v.f[VoiceDsp::FsY1];
    const Floats vs(p.vs), ivs(1.0f / p.vs), one(1.0f), limit(stateLimit);
    for (int i = 0; i < n; ++i)
    {
        k += kStep;
        const Floats g = gs[i];
        const Floats h = one + g;
        // d = y1 - y2: h (h d + s2) - g K Vs tanh(d / Vs) = s1 + g x
        const Floats target = s1 + g * in[i] - h * s2;
        const Floats gk = g * k;
        for (int iteration = 0; iteration < Iterations; ++iteration)
        {
            const Floats t = tanh(d * ivs);
            const Floats slope = gk * (one - t * t);
            d = (target + gk * vs * t - slope * d) / (h * h - slope);
        }
        const Floats y2 = s2 + g * d;
        const Floats y1 = y2 + d;
        s1 = clamp(y1 + y1 - s1, Floats(0.0f) - limit, limit);
        s2 = clamp(y2 + y2 - s2, Floats(0.0f) - limit, limit);
        out[i] = y2;
    }
    v.f[VoiceDsp::FsS1] = s1;
    v.f[VoiceDsp::FsS2] = s2;
    v.f[VoiceDsp::FsY1] = d;
}

/** Output of the filters that clip (R-E9): a little second harmonic and a smooth bend that starts at 0.72 of the
    clipping level and ends flat at that level. The DC that comes with the second harmonic is taken out again. */
void runOutputStage(const KernelParams& p, Lanes& v, int n, Floats* x)
{
    constexpr float kneeAt = 0.72f, square = 0.0028f;
    const Floats knee(kneeAt * p.clip), width(2.0f * (1.0f - kneeAt) * p.clip), perWidth(0.5f / ((1.0f - kneeAt) * p.clip));
    const Floats curve(square / p.clip), a(p.filterDcCoefficient), zero(0.0f), one(1.0f), half(0.5f);
    const Ints signBit(0x80000000u);
    Floats dc = v.f[VoiceDsp::FsOutputDc];
    for (int i = 0; i < n; ++i)
    {
        const Floats in = x[i] + curve * x[i] * x[i];
        const Floats size = abs(in);
        // Slope 1 - 3 t^2 + 2 t^3 across the bend
        const Floats t = clamp((size - knee) * perWidth, zero, one);
        const Floats bent = min(size, knee) + width * t * (one - t * t * (one - half * t));
        const Floats y = asFloat(asInt(bent) | (asInt(in) & signBit));
        const Floats d = (y - dc) * a;
        const Floats low = d + dc;
        dc = low + d;
        x[i] = y - low;
    }
    v.f[VoiceDsp::FsOutputDc] = dc;
}

template <Solver How>
void runFilter(const KernelParams& p, Lanes& v, int n, const Floats* in, const Floats* g, Floats k, Floats kStep, Floats* out)
{
    constexpr int steps = How == Solver::OneStep ? 1 : 2;
    switch (p.core)
    {
        case FilterCore::Ota:
            if (p.threeSections)
                runShortCascade<steps>(p, v, n, in, g, k, kStep, out);
            else if (p.averaged)
                runCascade<How, false, true>(p, v, n, in, g, k, kStep, out);
            else
                runCascade<How, false>(p, v, n, in, g, k, kStep, out);
            break;
        case FilterCore::Ladder: runCascade<How, true>(p, v, n, in, g, k, kStep, out); break;
        case FilterCore::Svf: runSvf<steps>(p, v, n, in, g, k, kStep, out); break;
        case FilterCore::SallenKey: runSallenKey<steps>(p, v, n, in, g, k, kStep, out); break;
    }
    if (p.clip > 0)
        runOutputStage(p, v, n, out);
}

/** Runs `stage(in, out)` with 2 n samples between the n samples of `in` and `out`. */
template <typename Stage>
void atTwiceTheRate(Lanes& v, int upState, int downState, const Floats* in, int n, Floats* out, const Stage& stage)
{
    Floats low[numUpStates + maxStepSamples], up[2 * maxStepSamples], high[numDownStates + 2 * maxStepSamples];
    std::copy_n(v.f + upState, numUpStates, low);
    std::copy_n(in, n, low + numUpStates);
    doubleRate(low, n, up);
    std::copy_n(low + n, numUpStates, v.f + upState);
    std::copy_n(v.f + downState, numDownStates, high);
    stage(up, high + numDownStates);
    halveRate(high, n, out);
    std::copy_n(high + 2 * n, numDownStates, v.f + downState);
}

void tap(const KernelGroup& group, float* KernelProbe::*member, const Floats* data, int n)
{
    for (int l = 0; l < lanes; ++l)
        if (auto* probe = group.probe[l]; probe != nullptr && probe->*member != nullptr)
            for (int i = 0; i < n; ++i)
            {
                float lane[lanes];
                data[i].store(lane);
                (probe->*member)[i] = lane[l];
            }
}

} // namespace

void POLYSUB_RENDER_GROUP(const KernelParams& p, const KernelGroup& group, float* bus)
{
    const int n = p.numSamples;
    Lanes v;
    v.load(group);

    Floats value[numChannelSlots], step[numChannelSlots];
    gather([&](int l) { return group.start[l]->data(); }, numChannels, value);
    gather([&](int l) { return group.end[l]->data(); }, numChannels, step);
    const Floats perSample(1.0f / static_cast<float>(n));
    for (int c = 0; c < numChannels; ++c)
        step[c] = (step[c] - value[c]) * perSample;

    alignas(32) Floats mix[maxStepSamples];
    Floats g[maxStepSamples], gHighpass[maxStepSamples]; // coefficients of both filters per sample
    Floats cutoffReach(0.0f); // log2(fc / fo) of the modulated filter at the highest value of the source
    Floats sine[maxStepSamples];
    Floats noiseMix[maxStepSamples]; // joins behind the clipping of the mixer
    const bool mixerClips = p.mixerLimit > 0, doubled = p.filterRate == 2;
    const bool cutoffMoves = p.xmodOn && p.xmodFilter;
    const bool highpassMoves = cutoffMoves && p.linkXmod && p.highpass != KernelParams::Highpass::bypass;

    // ---- Oscillators, sub, noise and mixer ---------------------------------------------------------------
    {
        alignas(32) Ring ring[4];
        for (int o = 0; o < 4; ++o)
        {
            for (int slot = 0; slot < blepTaps - 1; ++slot)
                v.f[VoiceDsp::FsBlep + (blepTaps - 1) * o + slot].store(ring[o][slot]);
            Floats(0.0f).store(ring[o][blepTaps - 1]);
        }

        Floats forced(0.0f);
        Ints forcedMask(0u);
        if (group.anyProbe)
        {
            float values[lanes] {};
            std::uint32_t mask[lanes] {};
            for (int l = 0; l < lanes; ++l)
                if (group.probe[l] != nullptr && group.probe[l]->forceSource)
                {
                    values[l] = group.probe[l]->forcedSource;
                    mask[l] = ~0u;
                }
            forced = Floats::load(values);
            forcedMask = Ints::load(mask);
        }

        const Floats one(1.0f), zero(0.0f), half(0.5f);
        Floats phaseResidue[3] = { v.f[VoiceDsp::FsResidue1], v.f[VoiceDsp::FsResidue2], v.f[VoiceDsp::FsResidue3] };
        Ints phase[3] = { v.u[VoiceDsp::UsPhase1], v.u[VoiceDsp::UsPhase2], v.u[VoiceDsp::UsPhase3] };
        Ints high[3] = { v.u[VoiceDsp::UsHigh1], v.u[VoiceDsp::UsHigh2], v.u[VoiceDsp::UsHigh3] };
        Floats dutyLast[3] = { v.f[VoiceDsp::FsDuty], v.f[VoiceDsp::FsDuty + 1], v.f[VoiceDsp::FsDuty + 2] };

        // ---- The source of the cross-modulation ----
        const int source = p.xmodSource, sourceWaves = p.waves[p.xmodSource];
        std::array<Trace, lanes> traces;
        // The straight line between two points of a sine lies inside its bend. With this factor on both points the
        // mean of the line is that of the sine: tan(x) / x, x being half the angle of one sample.
        const Floats halfAngle = value[ChInc1 + source] * Floats(std::numbers::pi_v<float> * toCycles);
        const Floats sineLevel = one + halfAngle * halfAngle * Floats(1.0f / 3.0f);
        struct SourceValue
        {
            Floats all, sine;
        };
        /** The waveforms of the source at full level, without a band limit. */
        const auto sourceAt = [&](Ints at, Ints isHigh)
        {
            const Floats saw = toFloatSigned(at ^ Ints(0x80000000u)) * Floats(toHalfCycles);
            SourceValue w { (sourceWaves & WaveSaw) != 0 ? saw : Floats(0.0f), Floats(0.0f) };
            if ((sourceWaves & WavePulse) != 0)
                w.all += select(isHigh, Floats(1.0f), Floats(-1.0f));
            if ((sourceWaves & WaveTri) != 0)
                w.all += Floats(1.0f) - Floats(2.0f) * abs(saw);
            if ((sourceWaves & WaveSine) != 0)
            {
                w.sine = sineLevel * sinPi(Floats(0.5f) - abs(saw));
                w.all += w.sine;
            }
            return w;
        };
        // Its course during the sample before: from `sourceFrom` to `sourceTo`, above that line by `sourceBow`, and in
        // the lanes of `jumps` through `courses`.
        SourceValue sourceNow { zero, zero };
        Floats sourceFrom = v.f[VoiceDsp::FsXmodFrom], sourceTo = v.f[VoiceDsp::FsXmodTo],
           sourceBow = v.f[VoiceDsp::FsXmodBow];
        std::array<ModulationCourse, lanes> courses;
        int jumps = 0;
        CutoffModulator cutoff(p.logFcMin, p.logFcMax), highpassCutoff(p.logFhMin, p.logFhMax);
        Floats logFc = value[ChLogFc], logFh = value[ChLogFh];
        if (p.xmodOn)
        {
            alignas(32) std::uint32_t none[lanes] {}; // a voice that has just started
            for (int l = 0; l < lanes; ++l)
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
            sourceFrom = select(Ints::load(none), sourceNow.all, sourceFrom);
            sourceTo = select(Ints::load(none), sourceNow.all, sourceTo);
            if (cutoffMoves)
            {
                cutoff.load(v.f + VoiceDsp::FsCutoff);
                // The waveforms have their extremes at the ends and in the middle of the cycle and at the edge of the pulse.
                const Floats duty = dutyLast[source];
                Floats most = forced, least = forced;
                if (moveMask(forcedMask) == 0)
                {
                    most = Floats(-8.0f);
                    least = Floats(8.0f);
                    const auto visit = [&](Floats x, Ints isHigh)
                    {
                        const Floats y = sourceAt(toIntTrunc(x * Floats(2147483520.0f)) + toIntTrunc(x * Floats(2147483520.0f)), isHigh).all;
                        most = max(most, y);
                        least = min(least, y);
                    };
                    const Ints up(~0u), down(0u);
                    visit(zero, up);
                    visit(duty, up);
                    visit(duty, down);
                    visit(half, half < duty);
                    visit(one, down);
                }
                const auto ahead = [&](int c) { return value[c] + Floats(static_cast<float>(n)) * step[c]; };
                const Floats depth0 = Floats(5.0f) * value[ChXmod], depth1 = Floats(5.0f) * ahead(ChXmod);
                cutoffReach = max(logFc, ahead(ChLogFc)) + max(max(depth0 * most, depth0 * least), max(depth1 * most, depth1 * least));
            }
            if (highpassMoves)
                highpassCutoff.load(v.f + VoiceDsp::FsCutoffHighpass);
        }

        Ints subCount = v.u[VoiceDsp::UsSubCount];
        Ints noiseState = v.u[VoiceDsp::UsNoise];
        Floats noise = v.f[VoiceDsp::FsNoise];

        for (int i = 0; i < n; ++i)
        {
            if (p.xmodOn)
            {
                value[ChXmod] += step[ChXmod];
                if (cutoffMoves)
                {
                    const Floats depth = Floats(5.0f) * value[ChXmod];
                    logFc += step[ChLogFc];
                    g[i] = cutoff.next(i, logFc, depth, sourceFrom, sourceTo, jumps, courses);
                    if (highpassMoves)
                    {
                        logFh += step[ChLogFh];
                        gHighpass[i] = highpassCutoff.next(i, logFh, depth, sourceFrom, sourceTo, jumps, courses);
                    }
                }
            }

            Floats sum = zero;
            Ints masterWrap(0u);
            float masterTime[lanes] {};
            for (int o = 0; o < 3; ++o)
            {
                if (!p.oscOn[o])
                    continue;

                // ---- Phase ----
                value[ChInc1 + o] += step[ChInc1 + o];
                Floats increment = value[ChInc1 + o];
                const bool pitchMoves = o < 2 && p.xmodOn && p.xmodPitch[o];
                const bool widthMoves = o < 2 && p.xmodOn && p.xmodWidth[o] && (p.waves[o] & WavePulse) != 0;
                const bool moves = pitchMoves || widthMoves;
                Floats pitch = zero, depth = zero;
                PitchModulation::Rates rates[lanes][ModulationCourse::maxPieces]; // of the pieces of `courses`
                if (pitchMoves)
                {
                    value[ChPitch1 + o] += step[ChPitch1 + o];
                    value[ChXmodPitch1 + o] += step[ChXmodPitch1 + o];
                    pitch = value[ChPitch1 + o];
                    depth = p.xmodLinear ? Floats(4.0f) * value[ChXmod] : value[ChXmodPitch1 + o];
                    const Floats a = depth * sourceFrom, b = depth * sourceTo, middle = half * (a + b), tracking(p.tracking[o]);
                    Ints special; // lanes in which the frequency has a corner inside the sample
                    if (p.xmodLinear)
                    {
                        const Floats ideal = exp2(min(pitch, Floats(40.0f)));
                        increment = ideal / (one + tracking * ideal) * max(zero, one + middle);
                        special = min(a, b) < Floats(-1.0f);
                    }
                    else
                    {
                        // The mean of 2^x along a line, as a series around its middle
                        const Floats x = Floats(halfLn2) * (b - a), x2 = x * x;
                        const Floats ideal = exp2(min(pitch + middle, Floats(40.0f)))
                                         * (one + x2 * (Floats(1.0f / 6.0f) + x2 * Floats(1.0f / 120.0f)));
                        increment = ideal / (one + tracking * ideal);
                        special = Floats(log2MaxIncrement) < pitch + max(a, b);
                    }
                    const int affected = jumps | (moveMask(special) & ~moveMask(forcedMask));
                    if (affected != 0)
                    {
                        alignas(32) float mean[lanes], pitchLane[lanes], depthLane[lanes], fromLane[lanes], toLane[lanes];
                        increment.store(mean);
                        pitch.store(pitchLane);
                        depth.store(depthLane);
                        sourceFrom.store(fromLane);
                        sourceTo.store(toLane);
                        for (int l = 0; l < lanes; ++l)
                        {
                            if ((affected & (1 << l)) == 0)
                                continue;
                            const PitchModulation m { p.xmodLinear, pitchLane[l], depthLane[l], p.tracking[o] };
                            mean[l] = (jumps & (1 << l)) != 0 ? m.follow(courses[static_cast<size_t>(l)], rates[l])
                                                              : m.rates(fromLane[l], toLane[l]).mean;
                        }
                        increment = Floats::load(mean);
                    }
                    increment = clamp(increment, one, Floats(maxIncrement));
                }
                const Floats exact = increment + phaseResidue[o];
                const Ints advance = toIntTrunc(exact);
                phaseResidue[o] = exact - toFloatSigned(advance);
                const Ints before = phase[o];
                Ints now = before + advance;
                const Ints wrap = lessU(now, before);

                // ---- Discontinuities ----
                const int waves = p.waves[o];
                Floats duty = dutyLast[o], dutyBase = duty, dutyDepth = zero;
                Ints highNow = high[o];
                Ints edge = (waves & WaveSaw) != 0 ? wrap : Ints(0u);
                if ((waves & WavePulse) != 0)
                {
                    value[ChDuty1 + o] += step[ChDuty1 + o];
                    dutyBase = duty = value[ChDuty1 + o];
                    if (widthMoves)
                    {
                        dutyDepth = Floats(0.5f - p.dutyMin[o]) * value[ChXmod];
                        duty += dutyDepth * sourceTo;
                    }
                    duty = clamp(duty, Floats(p.dutyMin[o]), Floats(1.0f - p.dutyMin[o]));
                    // Compared with 31 bits; a duty cycle of 1 becomes 2^31, which no phase reaches.
                    const Ints threshold =
                        asInt(select(duty < one, asFloat(toIntTrunc(duty * Floats(2147483648.0f))), asFloat(Ints(0x80000000u))));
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
                    alignas(32) std::uint32_t beforeLane[lanes], nowLane[lanes], advanceLane[lanes], highLane[lanes], highNowLane[lanes],
                        wrapLane[lanes], syncLane[lanes];
                    alignas(32) float dutyOldLane[lanes], dutyLane[lanes];
                    before.store(beforeLane);
                    now.store(nowLane);
                    advance.store(advanceLane);
                    high[o].store(highLane);
                    highNow.store(highNowLane);
                    wrap.store(wrapLane);
                    masterWrap.store(syncLane);
                    dutyLast[o].store(dutyOldLane);
                    duty.store(dutyLane);
                    alignas(32) float pitchLane[lanes], depthLane[lanes], dutyBaseLane[lanes], dutyDepthLane[lanes], fromLane[lanes],
                        toLane[lanes], bowLane[lanes];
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

                    for (int l = 0; l < lanes; ++l)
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
                        float phaseAfterReset = 0;

                        EdgeWriter writer(ring[o], i, l, waves, p.levels[o], highLane[l] != 0,
                                          p.xmodOn && o == source ? &traces[lane] : nullptr);
                        if (moves)
                        {
                            const PitchModulation byPitch { p.xmodLinear, pitchLane[l], depthLane[l], p.tracking[o] };
                            const WidthModulation byWidth { dutyBaseLane[l], dutyDepthLane[l], p.dutyMin[o] };
                            if ((jumps & (1 << l)) == 0)
                            {
                                setCourse(courses[lane], fromLane[l], toLane[l], bowLane[l]);
                                if (pitchMoves)
                                    rates[l][0] = byPitch.rates(fromLane[l], toLane[l]);
                            }
                            const ModulatedSample sample { courses[lane], pitchMoves ? &byPitch : nullptr, rates[l],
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
                        // Rounding disagreement at the very edge: follow the integer comparison.
                        if (!isReset && (waves & WavePulse) != 0 && writer.high != (highNowLane[l] != 0))
                            writer.flip(0.0f);

                        if (isReset)
                        {
                            nowLane[l] = static_cast<std::uint32_t>(
                                moves ? static_cast<double>(phaseAfterReset) * 4294967296.0
                                      : static_cast<double>(advanceLane[l]) * static_cast<double>(since));
                            highNowLane[l] = writer.high ? ~0u : 0u;
                            continue;
                        }
                        if (isMaster && wrapLane[l] != 0)
                            masterTime[l] = std::min(
                                0.999999f, moves ? writer.wrapTime
                                                 : static_cast<float>(nowLane[l]) / static_cast<float>(advanceLane[l]));
                    }
                    now = Ints::load(nowLane);
                    highNow = Ints::load(highNowLane);
                }
                if (isMaster)
                    masterWrap = wrap;
                phase[o] = now;
                high[o] = highNow;
                dutyLast[o] = duty;

                // ---- Waveforms: each at its own level, however many are on (R-E4) ----
                Floats wave = zero;
                if (waves != 0)
                {
                    const WaveLevels& level = p.levels[o];
                    const Floats saw = toFloatSigned(now ^ Ints(0x80000000u)) * Floats(toHalfCycles); // 2p - 1
                    if ((waves & WaveSaw) != 0)
                        wave = Floats(level.saw) * saw;
                    if ((waves & WavePulse) != 0)
                        wave += select(highNow, Floats(level.pulse), Floats(-level.pulse));
                    if ((waves & WaveTri) != 0)
                        wave += Floats(level.tri) * (one - Floats(2.0f) * abs(saw));
                    if ((waves & WaveSine) != 0)
                        wave += Floats(level.sine) * sinPi(Floats(0.5f) - abs(saw)); // -cos(2 pi p)
                }
                const Floats out = passRing(ring[o], i, wave);
                value[ChLevel1 + o] += step[ChLevel1 + o];
                sum += out * value[ChLevel1 + o];
                if (group.anyProbe)
                    for (int l = 0; l < lanes; ++l)
                        if (group.probe[l] != nullptr && group.probe[l]->oscillator[o] != nullptr)
                        {
                            float lane[lanes];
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
                        alignas(32) std::uint32_t phaseLane[lanes], advanceLane[lanes];
                        alignas(32) float toLane[lanes], bowLane[lanes];
                        now.store(phaseLane);
                        advance.store(advanceLane);
                        sourceTo.store(toLane);
                        sourceBow.store(bowLane);
                        const int forcedLanes = moveMask(forcedMask);
                        for (int l = 0; l < lanes; ++l)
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
                const Ints advance = toIntTrunc(value[ChInc1]);
                const Ints late = doubled ? shl<3>(advance) + shl<1>(advance) + advance : shl<2>(advance);
                const Floats saw = toFloatSigned((phase[0] - late) ^ Ints(0x80000000u)) * Floats(toHalfCycles);
                sine[i] = sinPi(Floats(0.5f) - abs(saw));
            }

            if (p.subOn)
            {
                const int wraps = moveMask(masterWrap);
                if (wraps != 0)
                {
                    alignas(32) std::uint32_t count[lanes];
                    subCount.store(count);
                    for (int l = 0; l < lanes; ++l)
                        if ((wraps & (1 << l)) != 0)
                        {
                            const std::uint32_t bit = p.subTwo ? 2u : 1u;
                            const bool was = (count[l] & bit) != 0;
                            ++count[l];
                            const bool is = (count[l] & bit) != 0;
                            if (was != is)
                                addStep(ring[3], i, l, masterTime[l], is ? 2.0f : -2.0f);
                        }
                    subCount = Ints::load(count);
                }
                const Ints up = p.subTwo ? shl<30>(subCount) : shl<31>(subCount);
                // sign bit set means +1
                const Floats level = asFloat((up & Ints(0x80000000u)) ^ asInt(Floats(-1.0f)));
                value[ChSub] += step[ChSub];
                sum += passRing(ring[3], i, level) * value[ChSub];
            }

            if (p.noiseOn)
            {
                if (i % p.oversampling == 0)
                {
                    noise = toBipolar(nextRandom(noiseState)) * Floats(p.whiteGain);
                    if (p.pink)
                    {
                        // Alternating poles and zeros: y = x + (pole - zero) * s, s = x + pole * s
                        Floats x = noise * Floats(p.pinkGain);
                        for (int k = 0; k < numPinkSections; ++k)
                        {
                            const auto index = static_cast<size_t>(k);
                            Floats& s = v.f[VoiceDsp::FsPink + k];
                            const Floats y = x + Floats(p.pinkPole[index] - p.pinkZero[index]) * s;
                            s = x + Floats(p.pinkPole[index]) * s;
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
                v.f[VoiceDsp::FsBlep + (blepTaps - 1) * o + slot] = Floats::load(ring[o][(n + slot) & ringMask]);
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
        for (int l = 0; l < lanes; ++l)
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
        Floats dc = v.f[VoiceDsp::FsDc];
        const Floats a(p.dcCoefficient);
        for (int i = 0; i < n; ++i)
        {
            // trapezoidal one-pole low-pass subtracted from the input
            const Floats d = (mix[i] - dc) * a;
            const Floats low = d + dc;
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
                           [&](const Floats* in, Floats* clipped)
                           { runSaturation(clip, v, VoiceDsp::FsClip, in, 2 * n, clipped); });
        else
            runSaturation(clip, v, VoiceDsp::FsClip, mix, n, mix);
        if (p.noiseOn)
            for (int i = 0; i < n; ++i)
                mix[i] += noiseMix[i];
    }
    if (group.anyProbe)
    {
        for (int l = 0; l < lanes; ++l)
            if (group.probe[l] != nullptr && group.probe[l]->inject != nullptr)
                for (int i = 0; i < n; ++i)
                {
                    float lane[lanes];
                    mix[i].store(lane);
                    lane[l] = group.probe[l]->inject[i];
                    mix[i] = Floats::load(lane);
                }
        tap(group, &KernelProbe::mixer, mix, n);
    }

    // ---- High-pass -------------------------------------------------------------------------------------------
    if (p.highpass != KernelParams::Highpass::bypass)
    {
        if (!highpassMoves)
        {
            Floats now = value[ChHpfG];
            for (int i = 0; i < n; ++i)
                gHighpass[i] = now += step[ChHpfG];
            CutoffModulator::rest(v.f + VoiceDsp::FsCutoffHighpass, now);
        }

        const Floats one(1.0f);
        if (p.highpass == KernelParams::Highpass::slope6)
        {
            Floats s = v.f[VoiceDsp::FsHpf1];
            for (int i = 0; i < n; ++i)
            {
                const Floats d = (mix[i] - s) * gHighpass[i] / (one + gHighpass[i]);
                const Floats low = d + s;
                s = low + d;
                mix[i] = mix[i] - low;
            }
            v.f[VoiceDsp::FsHpf1] = s;
        }
        else
        {
            Floats s1 = v.f[VoiceDsp::FsHpf1], s2 = v.f[VoiceDsp::FsHpf2], damp = value[ChHpfDamp];
            for (int i = 0; i < n; ++i)
            {
                damp += step[ChHpfDamp];
                const Floats hp = (mix[i] - (damp + gHighpass[i]) * s1 - s2) / (one + gHighpass[i] * (damp + gHighpass[i]));
                const Floats v1 = gHighpass[i] * hp;
                const Floats band = v1 + s1;
                s1 = band + v1;
                const Floats v2 = gHighpass[i] * band;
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
        Floats now = value[ChG];
        for (int i = 0; i < n; ++i)
            g[i] = now += step[ChG];
        CutoffModulator::rest(v.f + VoiceDsp::FsCutoff, now);
    }
    runBandLimit(p.bandG, v, VoiceDsp::FsBand, mix, n);
    {
        Ints floorState = v.u[VoiceDsp::UsFloor];
        for (int i = 0; i < n; ++i)
            mix[i] += toBipolar(nextRandom(floorState)) * Floats(noiseFloor);
        v.u[VoiceDsp::UsFloor] = floorState;
    }
    Floats out[maxStepSamples];
    if (doubled)
    {
        Floats gDoubled[maxStepSamples], before = v.f[VoiceDsp::FsLastG];
        for (int i = 0; i < n; ++i)
        {
            gDoubled[2 * i] = Floats(0.5f) * (before + g[i]);
            gDoubled[2 * i + 1] = before = g[i];
        }
        v.f[VoiceDsp::FsLastG] = before;
        // The ways to solve the loop leave different errors behind, so changing between them at audio rate would be
        // heard as aliasing. That is why a modulated cutoff counts with the highest value it can reach.
        Ints isHigh;
        if (cutoffMoves)
            isHigh = Floats(oneStepUpToLog2) < cutoffReach;
        else
            isHigh = Floats(oneStepUpTo) < max(g[0], g[n - 1]);
        auto solver = moveMask(isHigh) == 0 ? Solver::OneStep : Solver::TwoSteps;
        if (solver == Solver::TwoSteps && (p.core == FilterCore::Ota || p.core == FilterCore::Ladder) && !p.threeSections)
        {
            const Floats feedback = max(value[ChRes], value[ChRes] + Floats(static_cast<float>(n)) * step[ChRes]);
            const auto exceeds = [&](float limit) { return moveMask(isHigh & (Floats(limit) < feedback)) != 0; };
            if (!exceeds(correctedUpToFeedback))
                solver = exceeds(oneStepUpToFeedback) ? Solver::Corrected : Solver::OneStep;
        }
        atTwiceTheRate(v, VoiceDsp::FsUp, VoiceDsp::FsDown, mix, n, out,
                       [&](const Floats* in, Floats* filtered)
                       {
                           const Floats kStep = Floats(0.5f) * step[ChRes];
                           const auto run = [&]<Solver How>() { runFilter<How>(p, v, 2 * n, in, gDoubled, value[ChRes], kStep, filtered); };
                           if (solver == Solver::OneStep)
                               run.template operator()<Solver::OneStep>();
                           else if (solver == Solver::Corrected)
                               run.template operator()<Solver::Corrected>();
                           else
                               run.template operator()<Solver::TwoSteps>();
                       });
    }
    else
        runFilter<Solver::TwoSteps>(p, v, n, mix, g, value[ChRes], step[ChRes], out);
    if (group.anyProbe)
        tap(group, &KernelProbe::filter, out, n);

    // ---- Amplifier and pan ----------------------------------------------------------------------------------------
    if (p.ampVs > 0)
    {
        // The envelope is the current of this amplifier, so its overdrive depends on the filter output only.
        const Floats scale(1.0f / p.ampVs), most(p.ampPeak);
        runSaturation([&](Floats x) { return most * tanh(x * scale); }, v, VoiceDsp::FsAmp, out, n, out);
    }
    if (p.sineOn)
    {
        Floats gain = value[ChSine];
        for (int i = 0; i < n; ++i)
        {
            gain += step[ChSine];
            out[i] += sine[i] * gain;
        }
    }
    Floats left = value[ChLeft], right = value[ChRight];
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
        Floats l = value[ChLeft], r = value[ChRight];
        Floats voice[maxStepSamples];
        for (int i = 0; i < n; ++i)
        {
            l += step[ChLeft];
            r += step[ChRight];
            float a[lanes], b[lanes], c[lanes];
            l.store(a);
            r.store(b);
            for (int k = 0; k < lanes; ++k)
                c[k] = std::sqrt(a[k] * a[k] + b[k] * b[k]);
            voice[i] = out[i] * Floats::load(c);
        }
        tap(group, &KernelProbe::voice, voice, n);
    }

    v.store(group);
}

} // namespace polysub
