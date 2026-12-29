#pragma once

// Band-limited discontinuities of the oscillators and of the audio-rate modulation, and the change of rate around the
// filter (R-E4, R-E7, R-E9).

#include "Simd.h"

#include <cstddef>

namespace polysub
{
inline namespace POLYSUB_ISA
{

inline constexpr int blepTaps = 8;

/** Pending corrections of one signal for all lanes: ring[slot][lane]. The signal runs blepTaps / 2 oversampled
    samples behind, so as many samples before and after a discontinuity are corrected. */
using Ring = float[blepTaps][simd::lanes];
inline constexpr int ringMask = blepTaps - 1;

// ---- Residuals --------------------------------------------------------------------------------------------------
// What a band-limited discontinuity has more than a sharp one. One row per power of t, the time since the
// discontinuity at the current sample (0..1), one column per output sample.
//
// The kernel is a piecewise polynomial of the fourth degree with the smallest largest error (Remez) for fo = 88.2 kHz:
// flat within 0.04 dB up to 20 kHz, and 87 dB down wherever something would fold below 20 kHz. Integrated once it
// gives the residual of a step, twice that of a corner. For a jump of the curvature the kernel has no second moment
// either.

alignas(16) inline constexpr float stepResidual[6][blepTaps] = {
    { 0.00000000e+00f, 2.55817950e-03f, 1.08282910e-02f, -6.14460696e-02f,
      -5.00000000e-01f, 6.14460696e-02f, -1.08282910e-02f, -2.55817950e-03f },
    { 0.00000000e+00f, 1.27580716e-02f, -4.35099930e-02f, 8.11280585e-02f,
      8.99548236e-01f, 8.11280585e-02f, -4.35099930e-02f, 1.27580716e-02f },
    { -3.70101381e-03f, 2.50727023e-02f, -1.13772636e-01f, 4.13827832e-01f,
      -5.36809539e-03f, -4.02088894e-01f, 1.02052491e-01f, -1.79900752e-02f },
    { 3.64262532e-03f, 2.92205958e-03f, -4.27890800e-02f, 2.93384000e-01f,
      -5.05064500e-01f, 2.84567334e-01f, -3.85013895e-02f, 6.70460502e-03f },
    { 3.85061669e-03f, -4.72339617e-02f, 1.58436178e-01f, -2.45081618e-01f,
      1.54142631e-01f, -5.24202898e-03f, -2.65222372e-02f, 2.31962684e-03f },
    { -1.23404871e-03f, 1.47512398e-02f, -3.06388298e-02f, 1.81877973e-02f,
      1.81877973e-02f, -3.06388298e-02f, 1.47512398e-02f, -1.23404871e-03f },
};

alignas(16) inline constexpr float slopeResidual[7][blepTaps] = {
    { 0.00000000e+00f, 2.41433614e-04f, 1.12784788e-02f, -2.16889446e-02f,
      1.22732602e-01f, -2.16889446e-02f, 1.12784788e-02f, 2.41433614e-04f },
    { 0.00000000e+00f, 2.55817950e-03f, 1.08282910e-02f, -6.14460696e-02f,
      -5.00000000e-01f, 6.14460696e-02f, -1.08282910e-02f, -2.55817950e-03f },
    { 0.00000000e+00f, 6.37903579e-03f, -2.17549965e-02f, 4.05640292e-02f,
      4.49774118e-01f, 4.05640292e-02f, -2.17549965e-02f, 6.37903579e-03f },
    { -1.23367127e-03f, 8.35756743e-03f, -3.79242119e-02f, 1.37942611e-01f,
      -1.78936513e-03f, -1.34029631e-01f, 3.40174971e-02f, -5.99669175e-03f },
    { 9.10656330e-04f, 7.30514895e-04f, -1.06972700e-02f, 7.33459999e-02f,
      -1.26266125e-01f, 7.11418335e-02f, -9.62534736e-03f, 1.67615126e-03f },
    { 7.70123339e-04f, -9.44679234e-03f, 3.16872356e-02f, -4.90163236e-02f,
      3.08285263e-02f, -1.04840580e-03f, -5.30444743e-03f, 4.63925368e-04f },
    { -2.05674784e-04f, 2.45853996e-03f, -5.10647164e-03f, 3.03129956e-03f,
      3.03129956e-03f, -5.10647164e-03f, 2.45853996e-03f, -2.05674784e-04f },
};

alignas(16) inline constexpr float curveResidual[8][blepTaps] = {
    { 0.00000000e+00f, -1.59821051e-04f, 2.86167562e-03f, 1.82029700e-03f,
      0.00000000e+00f, -1.82029700e-03f, -2.86167562e-03f, 1.59821051e-04f },
    { 0.00000000e+00f, -2.74723890e-04f, 8.41795152e-03f, -2.54299682e-02f,
      1.17904684e-01f, -2.54299682e-02f, 8.41795152e-03f, -2.74723890e-04f },
    { 0.00000000e+00f, 4.85883695e-04f, 4.44477220e-03f, -3.11669287e-02f,
      -2.50000000e-01f, 3.11669287e-02f, -4.44477220e-03f, -4.85883695e-04f },
    { 0.00000000e+00f, 1.49019705e-03f, -6.37444678e-03f, 1.25699019e-02f,
      1.51341998e-01f, 1.25699019e-02f, -6.37444678e-03f, 1.49019705e-03f },
    { -5.33656999e-04f, 2.75627116e-03f, -1.07122394e-02f, 3.63663886e-02f,
      -2.45780428e-03f, -3.19164693e-02f, 7.54010509e-03f, -1.20121023e-03f },
    { 3.78955969e-04f, -5.59481178e-04f, -7.89666512e-04f, 1.29458914e-02f,
      -2.37283346e-02f, 1.32888002e-02f, -1.58129559e-03f, 2.85901616e-04f },
    { -9.64405365e-07f, -1.15918926e-03f, 4.62258601e-03f, -7.50286627e-03f,
      4.72187572e-03f, -7.02362349e-05f, -8.18584459e-04f, 3.00537126e-05f },
    { -4.15561531e-06f, 2.82539103e-04f, -6.50335682e-04f, 3.97284364e-04f,
      3.97284364e-04f, -6.50335682e-04f, 2.82539103e-04f, -4.15561531e-06f },
};

// The same for a kernel without overshoot, the B-spline of the sixth order: for signals that must stay positive.

alignas(16) inline constexpr float softStepResidual[7][blepTaps] = {
    { 0.00000000e+00f, 0.00000000e+00f, 1.38888889e-03f, 8.05555556e-02f,
      -5.00000000e-01f, -8.05555556e-02f, -1.38888889e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 8.33333333e-03f, 2.16666667e-01f,
      5.50000000e-01f, 2.16666667e-01f, 8.33333333e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 2.08333333e-02f, 2.08333333e-01f,
      0.00000000e+00f, -2.08333333e-01f, -2.08333333e-02f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 2.77777778e-02f, 5.55555556e-02f,
      -1.66666667e-01f, 5.55555556e-02f, 2.77777778e-02f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 2.08333333e-02f, -4.16666667e-02f,
      0.00000000e+00f, 4.16666667e-02f, -2.08333333e-02f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 8.33333333e-03f, -3.33333333e-02f,
      5.00000000e-02f, -3.33333333e-02f, 8.33333333e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 1.38888889e-03f, -6.94444444e-03f, 1.38888889e-02f,
      -1.38888889e-02f, 6.94444444e-03f, -1.38888889e-03f, 0.00000000e+00f },
};

alignas(16) inline constexpr float softSlopeResidual[8][blepTaps] = {
    { 0.00000000e+00f, 0.00000000e+00f, 1.98412698e-04f, 2.42063492e-02f,
      2.84523810e-01f, 2.42063492e-02f, 1.98412698e-04f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 1.38888889e-03f, 8.05555556e-02f,
      -5.00000000e-01f, -8.05555556e-02f, -1.38888889e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 4.16666667e-03f, 1.08333333e-01f,
      2.75000000e-01f, 1.08333333e-01f, 4.16666667e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 6.94444444e-03f, 6.94444444e-02f,
      0.00000000e+00f, -6.94444444e-02f, -6.94444444e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 6.94444444e-03f, 1.38888889e-02f,
      -4.16666667e-02f, 1.38888889e-02f, 6.94444444e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 4.16666667e-03f, -8.33333333e-03f,
      0.00000000e+00f, 8.33333333e-03f, -4.16666667e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 0.00000000e+00f, 1.38888889e-03f, -5.55555556e-03f,
      8.33333333e-03f, -5.55555556e-03f, 1.38888889e-03f, 0.00000000e+00f },
    { 0.00000000e+00f, 1.98412698e-04f, -9.92063492e-04f, 1.98412698e-03f,
      -1.98412698e-03f, 9.92063492e-04f, -1.98412698e-04f, 0.00000000e+00f },
};

/** One number per output sample of a residual. */
struct Taps
{
#if defined(POLYSUB_KERNEL_AVX2)
    simd::F8 all;

    static Taps load(const float* p) { return { simd::F8::load(p) }; }
    Taps operator*(float x) const { return { all * simd::F8(x) }; }
    Taps operator+(Taps b) const { return { all + b.all }; }
    void store(float* p) const { all.store(p); }
#else
    simd::F4 low, high;

    static Taps load(const float* p) { return { simd::F4::load(p), simd::F4::load(p + 4) }; }
    Taps operator*(float x) const { return { low * simd::F4(x), high * simd::F4(x) }; }
    Taps operator+(Taps b) const { return { low + b.low, high + b.high }; }
    void store(float* p) const
    {
        low.store(p);
        high.store(p + 4);
    }
#endif
};

/** The residual of a table for the time t. Those of one instant are added up before they go into the ring. */
template <std::size_t Rows>
Taps residual(const float (&table)[Rows][blepTaps], float t)
{
    Taps r = Taps::load(table[Rows - 1]);
    for (std::size_t row = Rows - 1; row > 0; --row)
        r = r * t + Taps::load(table[row - 1]);
    return r;
}
inline void addTaps(Ring& ring, int position, int lane, Taps taps)
{
    alignas(32) float r[blepTaps];
    taps.store(r);
    for (int k = 0; k < blepTaps; ++k)
        ring[(position + k) & ringMask][lane] += r[k];
}
inline void addStep(Ring& ring, int position, int lane, float t, float height)
{
    addTaps(ring, position, lane, residual(stepResidual, t) * height);
}

/** Takes the sample `position` out of the ring, after `now` has been added to the end of the delay. */
inline simd::Floats passRing(Ring& ring, int position, simd::Floats now)
{
    using simd::Floats;
    float* const entry = ring[(position + blepTaps / 2) & ringMask];
    (Floats::load(entry) + now).store(entry);
    float* const exit = ring[position & ringMask];
    const Floats out = Floats::load(exit);
    Floats(0.0f).store(exit);
    return out;
}

// ---- Twice the rate ---------------------------------------------------------------------------------------------
// Half-band filters with 15 taps for signals that are band-limited to 28 kHz at fo = 96 kHz. Way up: images 60 dB
// down (they are inaudible themselves). Way down: 86 dB down for all that would fold below 20 kHz.

inline constexpr int numUpStates = 7, numDownStates = 14;

/** Delay of the way up and down, in samples of the lower rate. */
inline constexpr int doubledDelay = 7;

/** `x` starts with numUpStates earlier samples, followed by n new ones; writes 2 n samples. */
inline void doubleRate(const simd::Floats* x, int n, simd::Floats* out)
{
    using simd::Floats;
    static constexpr float c[4] = { 0.614992099f, -0.154213106f, 0.049689558f, -0.011446178f };
    const Floats c0(c[0]), c1(c[1]), c2(c[2]), c3(c[3]);
    for (int i = 0; i < n; ++i, ++x)
    {
        out[2 * i] = x[3];
        out[2 * i + 1] = c0 * (x[3] + x[4]) + c1 * (x[2] + x[5]) + c2 * (x[1] + x[6]) + c3 * (x[0] + x[7]);
    }
}
/** `x` starts with numDownStates earlier samples, followed by 2 n new ones; writes n samples. */
inline void halveRate(const simd::Floats* x, int n, simd::Floats* out)
{
    using simd::Floats;
    static constexpr float c[4] = { 0.303507941f, -0.068371437f, 0.017470787f, -0.002631511f };
    const Floats c0(c[0]), c1(c[1]), c2(c[2]), c3(c[3]), half(0.5f);
    for (int i = 0; i < n; ++i, x += 2)
        out[i] = half * x[8] + c0 * (x[7] + x[9]) + c1 * (x[5] + x[11]) + c2 * (x[3] + x[13]) + c3 * (x[1] + x[15]);
}

} // namespace POLYSUB_ISA
} // namespace polysub
