#include "VoiceKernel.h"

#include "MathUtil.h"
#include "Simd.h"

namespace polysub
{

using namespace simd;

namespace
{

constexpr float toCycles = 1.0f / 4294967296.0f;
constexpr float toHalfCycles = 1.0f / 2147483648.0f;
constexpr float maxIncrement = 0.45f * 4294967296.0f;

// ---- Lanes <-> voices ----------------------------------------------------------------------------------

template <typename Get>
void gather(const Get& get, int n, F4* out)
{
    for (int k = 0; k < n; ++k)
    {
        const float lane[4] = { get(0)[k], get(1)[k], get(2)[k], get(3)[k] };
        out[k] = F4::load(lane);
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
        for (int k = 0; k < VoiceDsp::numFloatRaw; ++k)
        {
            float lane[4];
            f[k].store(lane);
            for (int l = 0; l < 4; ++l)
                g.voice[l]->f[k] = lane[l];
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

// ---- Band-limited steps -----------------------------------------------------------------------------------
// Residuals of a four-point third-order Lagrange kernel, integrated once (step) and twice (slope).
// `t` is the time since the discontinuity at the current sample, 0..1. The oscillator output runs two
// oversampled samples behind, so two samples before and two after a discontinuity are corrected.

/** Pending corrections of one signal for four lanes: ring[slot][lane]. */
using Ring = float[4][4];

void addStep(Ring& ring, int position, int lane, float t, float height)
{
    const float t2 = t * t;
    const float r0 = t2 * (t2 * (1.0f / 24.0f) - 1.0f / 12.0f);
    const float r1 = -1.0f / 24.0f + t2 * (0.5f + t * (1.0f / 6.0f - t * 0.125f));
    const float r2 = -0.5f + t * (1.0f + t * (-0.25f + t * (-1.0f / 3.0f + t * 0.125f)));
    const float r3 = 1.0f / 24.0f + t2 * (-1.0f / 6.0f + t * (1.0f / 6.0f - t * (1.0f / 24.0f)));
    ring[position & 3][lane] += height * r0;
    ring[(position + 1) & 3][lane] += height * r1;
    ring[(position + 2) & 3][lane] += height * r2;
    ring[(position + 3) & 3][lane] += height * r3;
}

/** `slope` is the change of slope per sample. */
void addSlope(Ring& ring, int position, int lane, float t, float slope)
{
    const float t2 = t * t;
    const float r0 = t2 * t * (t2 * (1.0f / 120.0f) - 1.0f / 36.0f);
    const float r1 = -7.0f / 360.0f + t * (-1.0f / 24.0f + t2 * (1.0f / 6.0f + t * (1.0f / 24.0f - t * 0.025f)));
    const float r2 =
        11.0f / 90.0f + t * (-0.5f + t * (0.5f + t * (-1.0f / 12.0f + t * (-1.0f / 12.0f + t * 0.025f))));
    const float r3 =
        -7.0f / 360.0f + t * (1.0f / 24.0f + t2 * (-1.0f / 18.0f + t * (1.0f / 24.0f - t * (1.0f / 120.0f))));
    ring[position & 3][lane] += slope * r0;
    ring[(position + 1) & 3][lane] += slope * r1;
    ring[(position + 2) & 3][lane] += slope * r2;
    ring[(position + 3) & 3][lane] += slope * r3;
}

/** The discontinuities of one signal during one sample: `t` samples before its end the signal jumps by `step` and
    its slope changes by `slope`. */
struct Trace
{
    static constexpr int capacity = 12;
    int count = 0;
    std::array<float, capacity> t {}, step {}, slope {};

    /** Keeps them in order, the latest first. */
    void add(float time, float height, float bend)
    {
        if (count == capacity)
            return;
        int at = count++;
        for (; at > 0 && t[static_cast<size_t>(at - 1)] > time; --at)
        {
            const auto to = static_cast<size_t>(at);
            t[to] = t[to - 1];
            step[to] = step[to - 1];
            slope[to] = slope[to - 1];
        }
        const auto to = static_cast<size_t>(at);
        t[to] = time;
        step[to] = height;
        slope[to] = bend;
    }
};

/** One lane of one oscillator during one sample that contains at least one discontinuity. */
struct EdgeWriter
{
    Ring& ring;
    int position;
    int lane;
    int waves;
    const WaveLevels& level;
    float rate;     ///< cycles per sample
    float dutyOld, dutyNew;
    bool high;
    Trace* trace = nullptr; ///< also takes the discontinuities, for the oscillators that this one modulates

    static float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

    void step(float t, float height)
    {
        addStep(ring, position, lane, t, height);
        if (trace != nullptr)
            trace->add(t, height, 0);
    }
    void bend(float t, float slope)
    {
        addSlope(ring, position, lane, t, slope);
        if (trace != nullptr)
            trace->add(t, 0, slope);
    }

    /** The phase runs from xa to xb (not wrapped) and reaches xb `tb` samples before the current one. */
    void segment(float xa, float xb, float tb)
    {
        const float invRate = rate > 0 ? 1.0f / rate : 0.0f;
        const auto timeAt = [&](float x) { return unit(tb + (xb - x) * invRate); };
        const bool wraps = xb >= 1.0f;

        if ((waves & WaveSaw) != 0 && wraps)
            step(timeAt(1.0f), -2.0f * level.saw);

        if ((waves & WaveTri) != 0)
        {
            if (xa < 0.5f && xb >= 0.5f)
                bend(timeAt(0.5f), -8.0f * rate * level.tri);
            if (wraps)
            {
                bend(timeAt(1.0f), 8.0f * rate * level.tri);
                if (xb >= 1.5f)
                    bend(timeAt(1.5f), -8.0f * rate * level.tri);
            }
        }

        if ((waves & WavePulse) == 0)
            return;
        const float up = 2.0f * level.pulse;
        if (!wraps)
        {
            const float e0 = xa - dutyOld, e1 = xb - dutyNew;
            const bool now = e1 < 0;
            if (now != high)
            {
                const float span = e1 - e0;
                const float part = span != 0 ? unit(e1 / span) : 0.0f;
                step(unit(tb + part * (xb - xa) * invRate), now ? up : -up);
                high = now;
            }
            return;
        }
        if (high && dutyNew < 1.0f)
        {
            step(timeAt(std::max(xa, dutyNew)), -up);
            high = false;
        }
        if (!high && dutyNew > 0.0f)
        {
            step(timeAt(1.0f), up);
            high = true;
        }
        if (high && xb - 1.0f >= dutyNew)
        {
            step(timeAt(1.0f + dutyNew), -up);
            high = false;
        }
    }

    /** Hard sync: the phase x (0..1) jumps to 0, `tr` samples before the current one. */
    void reset(float x, float tr)
    {
        float jump = 0, slope = 0;
        if ((waves & WaveSaw) != 0)
            jump += level.saw * (-2.0f * x);
        if ((waves & WaveTri) != 0)
        {
            jump += level.tri * (-2.0f + 4.0f * std::abs(x - 0.5f));
            slope += x < 0.5f ? 0.0f : level.tri * 8.0f;
        }
        if ((waves & WaveSine) != 0)
        {
            const float angle = 2.0f * std::numbers::pi_v<float> * x;
            jump += level.sine * (std::cos(angle) - 1.0f);
            slope -= level.sine * (2.0f * std::numbers::pi_v<float> * std::sin(angle));
        }
        if ((waves & WavePulse) != 0)
        {
            const bool now = dutyNew > 0.0f;
            if (now != high)
                jump += level.pulse * (now ? 2.0f : -2.0f);
            high = now;
        }
        if (jump != 0)
            step(tr, jump);
        if (slope != 0)
            bend(tr, slope * rate);
    }
};

// ---- Audio-rate modulation of the pitch -------------------------------------------------------------------------
// The phase of an oscillator is the integral of its frequency. A source that jumps does so between two samples, and
// a frequency taken once per sample would shift every jump to the next one. The error differs from cycle to cycle
// and is loud aliasing at large depths. So the mean of the frequency over the whole sample is used, from the source
// in continuous time.

constexpr float log2MaxIncrement = 30.847996907f; // log2(0.45) + 32
constexpr float halfLn2 = 0.34657359f;

/** How the source sets the increment of one oscillator. */
struct PitchModulation
{
    bool linear;
    float pitch, depth; ///< log2 of the increment without the source; octaves (linear: factor) per unit of the source
    float tracking;

    float tracked(float ideal) const { return ideal / (1.0f + tracking * ideal); }

    /** Mean increment while the source moves in a straight line from s0 to s1. */
    float mean(float s0, float s1) const
    {
        const auto [low, high] = std::minmax({ depth * s0, depth * s1 });
        if (linear)
        {
            const float a = 1.0f + low, b = 1.0f + high;
            const float factor = a >= 0 ? 0.5f * (a + b) : (b > 0 ? 0.5f * b * b / (b - a) : 0.0f);
            return std::min(tracked(std::exp2(std::min(pitch, 40.0f))) * factor, maxIncrement);
        }
        const float from = pitch + low, span = high - low;
        if (from >= log2MaxIncrement)
            return tracked(maxIncrement);
        // The part of the sample before the limit is reached. The span is not taken from the sums with the pitch,
        // which are too coarse for it.
        const float part = pitch + high > log2MaxIncrement ? std::min((log2MaxIncrement - from) / span, 1.0f) : 1.0f;
        const float x = span * part * 2.0f * halfLn2;
        const float rising = std::exp2(from) * (x > 1.0e-3f ? std::expm1(x) / x : 1.0f + 0.5f * x);
        return tracked(rising * part + maxIncrement * (1.0f - part));
    }

    /** Mean over a sample that contains the discontinuities of `trace`; `value` and `slope` belong to its end. */
    float mean(const Trace& trace, float value, float slope) const
    {
        float sum = 0, until = 0;
        for (int i = 0; i <= trace.count; ++i)
        {
            const auto k = static_cast<size_t>(i);
            const float time = i < trace.count ? trace.t[k] : 1.0f, length = time - until;
            const float before = value - slope * length;
            if (length > 0)
                sum += length * mean(before, value);
            if (i < trace.count)
            {
                value = before - trace.step[k];
                slope -= trace.slope[k];
                until = time;
            }
        }
        return sum;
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
void runSaturation(const Curve& curve, Lanes& v, int state, F4* x, int n)
{
    F4 before = v.f[state], y = v.f[state + 1];
    const F4 half(0.5f), offset(0.387298335f), outer(5.0f / 12.0f), middle(2.0f / 3.0f), back(0.5f);
    for (int i = 0; i < n; ++i)
    {
        const F4 centre = half * (x[i] + before), reach = offset * (x[i] - before);
        before = x[i];
        // The weights 5/18, 8/18, 5/18 times 1 + back
        y = outer * (curve(centre - reach) + curve(centre + reach)) + middle * curve(centre) - back * y;
        x[i] = y;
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
/** Uniform noise of this amplitude has an RMS of 1e-5. */
constexpr float noiseFloor = 1.7320508e-5f;

/** Core A. Zero-delay feedback with trapezoidal integrators; Newton steps on the whole loop.
    `Averaged` (OTA form without asymmetry only): the feedback drives the first section far into its saturation,
    and the overtones of that fold back onto the tone of a self-oscillating filter. The section then takes the mean
    of its current while its voltage moves in a straight line from sample to sample (Gauss, three points) instead of
    the mean of the two ends. For small signals both are the same. */
template <bool Ladder, bool Averaged = false>
void runCascade(const KernelParams& p, Lanes& v, const F4* in, const F4* gs, F4 k, F4 kStep, F4* out)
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

    for (int i = 0; i < p.numSamples; ++i)
    {
        k += kStep;
        const F4 g = gs[i];
        const F4 u = (one + comp * k) * in[i] + k * restF;
        const F4 idle = g * restS;
        const F4 e1 = s1 - idle, e2 = s2 - idle, e3 = s3 - idle, e4 = s4 - idle;
        const F4 start = y1, gMean = F4(0.5f) * (gBefore + g); // the mean g of the averaged form
        F4 y0;

        for (int iteration = 0; iteration < 2; ++iteration)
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
void runShortCascade(const KernelParams& p, Lanes& v, const F4* in, const F4* gs, F4 k, F4 kStep, F4* out)
{
    F4 s2 = v.f[VoiceDsp::FsS2], s3 = v.f[VoiceDsp::FsS3], s4 = v.f[VoiceDsp::FsS4];
    F4 y1 = v.f[VoiceDsp::FsY1], y2 = v.f[VoiceDsp::FsY2], y3 = v.f[VoiceDsp::FsY3], y4 = v.f[VoiceDsp::FsY4];
    const F4 vs(p.vs), ivs(1.0f / p.vs), vf(p.vf), ivf(1.0f / p.vf), one(1.0f), comp(p.compensation);
    const F4 a0(p.weights[0]), a1(p.weights[1]), a2(p.weights[2]), a3(p.weights[3]);
    const F4 limit(stateLimit), minusLimit(-stateLimit);

    for (int i = 0; i < p.numSamples; ++i)
    {
        k += kStep;
        const F4 g = gs[i], gvs = g * vs;
        const F4 u = (one + comp * k) * in[i];

        for (int iteration = 0; iteration < 2; ++iteration)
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
    v.f[VoiceDsp::FsG1] = gs[p.numSamples - 1];
    v.f[VoiceDsp::FsS2] = s2;
    v.f[VoiceDsp::FsS3] = s3;
    v.f[VoiceDsp::FsS4] = s4;
    v.f[VoiceDsp::FsY1] = y1;
    v.f[VoiceDsp::FsY2] = y2;
    v.f[VoiceDsp::FsY3] = y3;
    v.f[VoiceDsp::FsY4] = y4;
}

/** Core B. `damp` is 1/Q. */
void runSvf(const KernelParams& p, Lanes& v, const F4* in, const F4* gs, F4 damp, F4 dampStep, F4* out)
{
    F4 s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], bp = v.f[VoiceDsp::FsY1];
    const F4 vs(p.vs), ivs(1.0f / p.vs), one(1.0f), limit(stateLimit);
    const F4 leastBandpass(static_cast<float>(1.0 / bandpassQ));
    for (int i = 0; i < p.numSamples; ++i)
    {
        damp += dampStep;
        const F4 g = gs[i], x = in[i];
        // bp (1 + g (damp + 1 + g)) - g Vs tanh(bp / Vs) = s1 + g (x - s2)
        const F4 linear = one + g * (damp + one + g);
        const F4 target = s1 + g * (x - s2);
        for (int iteration = 0; iteration < 2; ++iteration)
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
void runSallenKey(const KernelParams& p, Lanes& v, const F4* in, const F4* gs, F4 k, F4 kStep, F4* out)
{
    F4 s1 = v.f[VoiceDsp::FsS1], s2 = v.f[VoiceDsp::FsS2], d = v.f[VoiceDsp::FsY1];
    const F4 vs(p.vs), ivs(1.0f / p.vs), one(1.0f), limit(stateLimit);
    for (int i = 0; i < p.numSamples; ++i)
    {
        k += kStep;
        const F4 g = gs[i];
        const F4 h = one + g;
        // d = y1 - y2: h (h d + s2) - g K Vs tanh(d / Vs) = s1 + g x
        const F4 target = s1 + g * in[i] - h * s2;
        const F4 gk = g * k;
        for (int iteration = 0; iteration < 2; ++iteration)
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
void runOutputStage(const KernelParams& p, Lanes& v, F4* x)
{
    constexpr float kneeAt = 0.72f, square = 0.0028f;
    const F4 knee(kneeAt * p.clip), width(2.0f * (1.0f - kneeAt) * p.clip), perWidth(0.5f / ((1.0f - kneeAt) * p.clip));
    const F4 curve(square / p.clip), a(p.dcCoefficient), zero(0.0f), one(1.0f), half(0.5f);
    const I4 signBit(0x80000000u);
    F4 dc = v.f[VoiceDsp::FsOutputDc];
    for (int i = 0; i < p.numSamples; ++i)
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

    F4 value[numChannels], step[numChannels];
    gather([&](int l) { return group.start[l]->data(); }, numChannels, value);
    gather([&](int l) { return group.end[l]->data(); }, numChannels, step);
    const F4 perSample(1.0f / static_cast<float>(n));
    for (int c = 0; c < numChannels; ++c)
        step[c] = (step[c] - value[c]) * perSample;

    alignas(16) F4 mix[maxStepSamples];
    F4 cutoffMod[maxStepSamples]; // octaves
    F4 sine[maxStepSamples];
    F4 noiseMix[maxStepSamples]; // joins behind the clipping of the mixer
    const bool mixerClips = p.mixerLimit > 0;

    // ---- Oscillators, sub, noise and mixer ---------------------------------------------------------------
    {
        alignas(16) Ring ring[4];
        for (int o = 0; o < 4; ++o)
        {
            for (int slot = 0; slot < 3; ++slot)
                v.f[VoiceDsp::FsBlep + 3 * o + slot].store(ring[o][slot]);
            F4(0.0f).store(ring[o][3]);
        }
        alignas(16) Ring plainRing; // the cross-modulation source without its waveform levels
        for (int slot = 0; slot < 3; ++slot)
            v.f[VoiceDsp::FsPlain + slot].store(plainRing[slot]);
        F4(0.0f).store(plainRing[3]);
        F4 plainLast = v.f[VoiceDsp::FsPlain + 3];
        static constexpr WaveLevels noLevels;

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
        const int source = p.xmodSource;
        F4 phaseResidue[3] = { v.f[VoiceDsp::FsResidue1], v.f[VoiceDsp::FsResidue2], v.f[VoiceDsp::FsResidue3] };
        I4 phase[3] = { v.u[VoiceDsp::UsPhase1], v.u[VoiceDsp::UsPhase2], v.u[VoiceDsp::UsPhase3] };
        I4 high[3] = { v.u[VoiceDsp::UsHigh1], v.u[VoiceDsp::UsHigh2], v.u[VoiceDsp::UsHigh3] };
        F4 dutyLast[3] = { v.f[VoiceDsp::FsDuty], v.f[VoiceDsp::FsDuty + 1], v.f[VoiceDsp::FsDuty + 2] };
        F4 last[3] = { v.f[VoiceDsp::FsOut], v.f[VoiceDsp::FsOut + 1], v.f[VoiceDsp::FsOut + 2] };
        F4 modulated[2] = { v.f[VoiceDsp::FsXmodInc], v.f[VoiceDsp::FsXmodInc + 1] };
        const bool modulatesPitch = p.xmodOn && (p.xmodPitch[0] || p.xmodPitch[1]);
        std::array<Trace, 4> traces;
        // The straight line between two points of a sine lies inside its bend. With this factor on both points the
        // mean of the line is that of the sine: tan(x) / x, x being half the angle of one sample.
        const F4 halfAngle = value[ChInc1 + source] * F4(std::numbers::pi_v<float> * toCycles);
        const F4 sineLevel = one + halfAngle * halfAngle * F4(1.0f / 3.0f);
        /** The waveforms of the modulation source at full level, without a band limit. */
        const auto plainSource = [&](I4 at, I4 isHigh)
        {
            const int waves = p.waves[p.xmodSource];
            const F4 saw = toFloatSigned(at ^ I4(0x80000000u)) * F4(toHalfCycles);
            F4 w = (waves & WaveSaw) != 0 ? saw : F4(0.0f);
            if ((waves & WavePulse) != 0)
                w += select(isHigh, F4(1.0f), F4(-1.0f));
            if ((waves & WaveTri) != 0)
                w += F4(1.0f) - F4(2.0f) * abs(saw);
            if ((waves & WaveSine) != 0)
                w += sineLevel * sinPi(F4(0.5f) - abs(saw));
            return w;
        };
        F4 sourceBefore = modulatesPitch ? plainSource(phase[p.xmodSource], high[p.xmodSource]) : F4(0.0f);
        I4 subCount = v.u[VoiceDsp::UsSubCount];
        I4 noiseState = v.u[VoiceDsp::UsNoise];
        F4 noise = v.f[VoiceDsp::FsNoise];

        for (int i = 0; i < n; ++i)
        {
            F4 modulator = zero, modulation = zero;
            if (p.xmodOn)
            {
                value[ChXmod] += step[ChXmod];
                modulator = select(forcedMask, forced, p.xmodPlain ? plainLast : last[source]);
                modulation = value[ChXmod] * modulator;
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
                if (o < 2 && p.xmodPitch[o])
                {
                    // From the source during the sample before; only a voice that has just started has none yet.
                    increment = clamp(select(F4(0.0f) < modulated[o], modulated[o], increment), F4(1.0f),
                                      F4(maxIncrement));
                }
                const F4 exact = increment + phaseResidue[o];
                const I4 advance = toIntTrunc(exact);
                phaseResidue[o] = exact - toFloatSigned(advance);
                const I4 before = phase[o];
                I4 now = before + advance;
                const I4 wrap = lessU(now, before);

                // ---- Discontinuities ----
                const int waves = p.waves[o];
                F4 duty = dutyLast[o];
                I4 highNow = high[o];
                I4 edge = (waves & WaveSaw) != 0 ? wrap : I4(0u);
                if ((waves & WavePulse) != 0)
                {
                    value[ChDuty1 + o] += step[ChDuty1 + o];
                    F4 raw = value[ChDuty1 + o];
                    if (o < 2 && p.xmodWidth[o])
                        raw += F4(0.5f - p.dutyMin[o]) * modulation;
                    duty = clamp(raw, F4(p.dutyMin[o]), F4(1.0f - p.dutyMin[o]));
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
                if (isMaster)
                    edges |= moveMask(wrap);
                if (isSlave)
                    edges |= moveMask(masterWrap);

                if (edges != 0)
                {
                    alignas(16) std::uint32_t beforeLane[4], nowLane[4], advanceLane[4], highLane[4], wrapLane[4],
                        syncLane[4];
                    alignas(16) float dutyOldLane[4], dutyLane[4];
                    before.store(beforeLane);
                    now.store(nowLane);
                    advance.store(advanceLane);
                    high[o].store(highLane);
                    wrap.store(wrapLane);
                    masterWrap.store(syncLane);
                    dutyLast[o].store(dutyOldLane);
                    duty.store(dutyLane);
                    alignas(16) std::uint32_t highNowLane[4];
                    highNow.store(highNowLane);

                    for (int l = 0; l < 4; ++l)
                    {
                        if ((edges & (1 << l)) == 0)
                            continue;
                        const float rate = static_cast<float>(advanceLane[l]) * toCycles;
                        const float from = static_cast<float>(beforeLane[l]) * toCycles;
                        // The end phase is taken from the wrapped integer, so that it stays exact near 1.
                        const float to = static_cast<float>(nowLane[l]) * toCycles + (wrapLane[l] != 0 ? 1.0f : 0.0f);
                        const bool isReset = isSlave && syncLane[l] != 0;
                        const float since = masterTime[l];

                        /** Corrections of the whole sample for one signal. Returns the state of the pulse. */
                        const auto correct = [&](Ring& target, const WaveLevels& level, Trace* trace)
                        {
                            EdgeWriter writer { target, i, l, waves, level, rate, dutyOldLane[l],
                                                dutyLane[l], highLane[l] != 0, trace };
                            if (isReset)
                            {
                                const float until = from + rate * (1.0f - since);
                                writer.segment(from, until, since);
                                writer.reset(until >= 1.0f ? until - 1.0f : until, since);
                                writer.segment(0.0f, rate * since, 0.0f);
                            }
                            else if (waves != 0)
                            {
                                writer.segment(from, to, 0.0f);
                                if ((waves & WavePulse) != 0 && writer.high != (highNowLane[l] != 0))
                                {
                                    // Rounding disagreement at the very edge: follow the integer comparison.
                                    writer.step(0.0f, level.pulse * (writer.high ? -2.0f : 2.0f));
                                }
                            }
                            return writer.high;
                        };
                        Trace* const trace = modulatesPitch && o == source ? &traces[static_cast<size_t>(l)] : nullptr;
                        const bool highAfter = correct(ring[o], p.levels[o], p.xmodPlain ? nullptr : trace);
                        if (p.xmodPlain && o == source)
                            correct(plainRing, noLevels, trace);

                        if (isReset)
                        {
                            nowLane[l] = static_cast<std::uint32_t>(static_cast<double>(advanceLane[l])
                                                                    * static_cast<double>(since));
                            highNowLane[l] = highAfter ? ~0u : 0u;
                            continue;
                        }
                        if (isMaster && wrapLane[l] != 0)
                            masterTime[l] =
                                std::min(0.999999f, static_cast<float>(nowLane[l]) / static_cast<float>(advanceLane[l]));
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
                if (waves != 0)
                {
                    const F4 saw = toFloatSigned(now ^ I4(0x80000000u)) * F4(toHalfCycles); // 2p - 1
                    const auto addWaves = [&](Ring& target, const WaveLevels& level)
                    {
                        F4 w = (waves & WaveSaw) != 0 ? F4(level.saw) * saw : zero;
                        if ((waves & WavePulse) != 0)
                            w += select(highNow, F4(level.pulse), F4(-level.pulse));
                        if ((waves & WaveTri) != 0)
                            w += F4(level.tri) * (one - F4(2.0f) * abs(saw));
                        if ((waves & WaveSine) != 0)
                            w += F4(level.sine) * sinPi(F4(0.5f) - abs(saw)); // -cos(2 pi p)
                        float* entry = target[(i + 2) & 3];
                        (F4::load(entry) + w).store(entry);
                    };
                    addWaves(ring[o], p.levels[o]);
                    if (p.xmodPlain && o == source)
                        addWaves(plainRing, noLevels);
                }
                if (modulatesPitch && o == source)
                {
                    const F4 sourceNow = plainSource(now, highNow);
                    const F4 from = select(forcedMask, forced, sourceBefore), to = select(forcedMask, forced, sourceNow);
                    for (int target = 0; target < 2; ++target)
                    {
                        if (!p.xmodPitch[target])
                            continue;
                        const auto t = static_cast<size_t>(target);
                        value[ChPitch1 + target] += step[ChPitch1 + target];
                        value[ChXmodPitch1 + target] += step[ChXmodPitch1 + target];
                        const F4 pitch = value[ChPitch1 + target];
                        const F4 depth = p.xmodLinear ? F4(4.0f) * value[ChXmod] : value[ChXmodPitch1 + target];
                        const F4 a = depth * from, b = depth * to, middle = half * (a + b), tracking(p.tracking[target]);
                        I4 special; // lanes in which the frequency has a corner inside the sample
                        F4 mean;
                        if (p.xmodLinear)
                        {
                            const F4 ideal = exp2(min(pitch, F4(40.0f)));
                            mean = ideal / (one + tracking * ideal) * max(zero, one + middle);
                            special = min(a, b) < F4(-1.0f);
                        }
                        else
                        {
                            // The mean of 2^x along a line, as a series around its middle
                            const F4 x = F4(halfLn2) * (b - a), x2 = x * x;
                            const F4 ideal = exp2(min(pitch + middle, F4(40.0f)))
                                             * (one + x2 * (F4(1.0f / 6.0f) + x2 * F4(1.0f / 120.0f)));
                            mean = ideal / (one + tracking * ideal);
                            special = F4(log2MaxIncrement) < pitch + max(a, b);
                        }
                        const int lanes = (edges | moveMask(special)) & ~moveMask(forcedMask);
                        if (lanes != 0)
                        {
                            alignas(16) float meanLane[4], pitchLane[4], depthLane[4], fromLane[4], toLane[4];
                            alignas(16) std::uint32_t phaseLane[4], advanceLane[4];
                            mean.store(meanLane);
                            pitch.store(pitchLane);
                            depth.store(depthLane);
                            from.store(fromLane);
                            to.store(toLane);
                            now.store(phaseLane);
                            advance.store(advanceLane);
                            for (int l = 0; l < 4; ++l)
                            {
                                if ((lanes & (1 << l)) == 0)
                                    continue;
                                const PitchModulation m { p.xmodLinear, pitchLane[l], depthLane[l], p.tracking[t] };
                                const Trace& trace = traces[static_cast<size_t>(l)];
                                if (trace.count == 0)
                                {
                                    meanLane[l] = m.mean(fromLane[l], toLane[l]);
                                    continue;
                                }
                                // Slope at the end of the sample
                                const float rate = static_cast<float>(advanceLane[l]) * toCycles;
                                const float at = static_cast<float>(phaseLane[l]) * toCycles;
                                float slope = (waves & WaveSaw) != 0 ? 2.0f * rate : 0.0f;
                                if ((waves & WaveTri) != 0)
                                    slope += (at < 0.5f ? 4.0f : -4.0f) * rate;
                                if ((waves & WaveSine) != 0)
                                {
                                    const float angle = 2.0f * std::numbers::pi_v<float>;
                                    slope += angle * rate * std::sin(angle * at);
                                }
                                meanLane[l] = m.mean(trace, toLane[l], slope);
                            }
                            mean = F4::load(meanLane);
                        }
                        modulated[target] = max(mean, one); // 0 stands for none
                    }
                    if (edges != 0)
                        for (auto& trace : traces)
                            trace.count = 0;
                    sourceBefore = sourceNow;
                }
                float* exit = ring[o][i & 3];
                last[o] = F4::load(exit);
                zero.store(exit);
                if (p.xmodPlain && o == source)
                {
                    float* plainExit = plainRing[i & 3];
                    plainLast = F4::load(plainExit);
                    zero.store(plainExit);
                }
                value[ChLevel1 + o] += step[ChLevel1 + o];
                sum += last[o] * value[ChLevel1 + o];
            }

            if (p.sineOn)
            {
                const F4 saw = toFloatSigned(phase[0] ^ I4(0x80000000u)) * F4(toHalfCycles);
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
                float* entry = ring[3][(i + 2) & 3];
                (F4::load(entry) + level).store(entry);
                float* exit = ring[3][i & 3];
                value[ChSub] += step[ChSub];
                sum += F4::load(exit) * value[ChSub];
                zero.store(exit);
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
            if (p.xmodFilter)
                cutoffMod[i] = F4(5.0f) * modulation;
            if (group.anyProbe)
                for (int o = 0; o < 3; ++o)
                    for (int l = 0; l < 4; ++l)
                        if (group.probe[l] != nullptr && group.probe[l]->oscillator[o] != nullptr)
                        {
                            float lane[4];
                            last[o].store(lane);
                            group.probe[l]->oscillator[o][i] = lane[l];
                        }
        }

        for (int o = 0; o < 4; ++o)
            for (int slot = 0; slot < 3; ++slot)
                v.f[VoiceDsp::FsBlep + 3 * o + slot] = F4::load(ring[o][(n + slot) & 3]);
        // Without levels both signals are the same; the state is kept ready for a change of style.
        for (int slot = 0; slot < 3; ++slot)
            v.f[VoiceDsp::FsPlain + slot] = F4::load((p.xmodPlain ? plainRing : ring[source])[(n + slot) & 3]);
        v.f[VoiceDsp::FsPlain + 3] = p.xmodPlain ? plainLast : last[source];
        for (int o = 0; o < 3; ++o)
        {
            v.f[VoiceDsp::FsResidue1 + o] = phaseResidue[o];
            v.u[VoiceDsp::UsPhase1 + o] = phase[o];
            v.u[VoiceDsp::UsHigh1 + o] = high[o];
            v.f[VoiceDsp::FsDuty + o] = dutyLast[o];
            v.f[VoiceDsp::FsOut + o] = last[o];
        }
        for (int o = 0; o < 2; ++o)
            v.f[VoiceDsp::FsXmodInc + o] = modulatesPitch && p.xmodPitch[o] ? modulated[o] : F4(0.0f);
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
        runSaturation(Clip(p.mixerLimit), v, VoiceDsp::FsClip, mix, n);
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

    // ---- Cutoff per sample ----------------------------------------------------------------------------------
    F4 g[maxStepSamples];
    const F4 pi(std::numbers::pi_v<float>);
    if (p.highpass != KernelParams::Highpass::bypass)
    {
        F4 gh = value[ChHpfG];
        if (p.xmodFilter && p.linkXmod)
        {
            F4 logFh = value[ChLogFh];
            for (int i = 0; i < n; ++i)
            {
                logFh += step[ChLogFh];
                g[i] = tan(pi * exp2(clamp(logFh + cutoffMod[i], F4(p.logFhMin), F4(-1.15200309f)))); // 0.45 fo
            }
        }
        else
            for (int i = 0; i < n; ++i)
                g[i] = gh += step[ChHpfG];

        const F4 one(1.0f);
        if (p.highpass == KernelParams::Highpass::slope6)
        {
            F4 s = v.f[VoiceDsp::FsHpf1];
            for (int i = 0; i < n; ++i)
            {
                const F4 d = (mix[i] - s) * g[i] / (one + g[i]);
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
                const F4 hp = (mix[i] - (damp + g[i]) * s1 - s2) / (one + g[i] * (damp + g[i]));
                const F4 v1 = g[i] * hp;
                const F4 band = v1 + s1;
                s1 = band + v1;
                const F4 v2 = g[i] * band;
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
    if (p.xmodFilter)
    {
        F4 logFc = value[ChLogFc];
        for (int i = 0; i < n; ++i)
        {
            logFc += step[ChLogFc];
            g[i] = tan(pi * exp2(clamp(logFc + cutoffMod[i], F4(p.logFcMin), F4(p.logFcMax))));
        }
    }
    else
    {
        F4 gf = value[ChG];
        for (int i = 0; i < n; ++i)
            g[i] = gf += step[ChG];
    }
    if (p.core == FilterCore::Ota || p.core == FilterCore::Ladder)
        runBandLimit(p.bandG, v, VoiceDsp::FsBand, mix, n);
    {
        I4 floorState = v.u[VoiceDsp::UsFloor];
        for (int i = 0; i < n; ++i)
            mix[i] += toBipolar(nextRandom(floorState)) * F4(noiseFloor);
        v.u[VoiceDsp::UsFloor] = floorState;
    }
    F4 out[maxStepSamples];
    switch (p.core)
    {
        case FilterCore::Ota:
            if (p.threeSections)
                runShortCascade(p, v, mix, g, value[ChRes], step[ChRes], out);
            else if (p.averaged)
                runCascade<false, true>(p, v, mix, g, value[ChRes], step[ChRes], out);
            else
                runCascade<false>(p, v, mix, g, value[ChRes], step[ChRes], out);
            break;
        case FilterCore::Ladder: runCascade<true>(p, v, mix, g, value[ChRes], step[ChRes], out); break;
        case FilterCore::Svf: runSvf(p, v, mix, g, value[ChRes], step[ChRes], out); break;
        case FilterCore::SallenKey: runSallenKey(p, v, mix, g, value[ChRes], step[ChRes], out); break;
    }
    if (p.clip > 0)
        runOutputStage(p, v, out);
    if (group.anyProbe)
        tap(group, &KernelProbe::filter, out, n);

    // ---- Amplifier and pan ----------------------------------------------------------------------------------------
    if (p.ampVs > 0)
    {
        // The envelope is the current of this amplifier, so its overdrive depends on the filter output only.
        const F4 scale(1.0f / p.ampVs), most(p.ampPeak);
        runSaturation([&](F4 x) { return most * tanh(x * scale); }, v, VoiceDsp::FsAmp, out, n);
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
