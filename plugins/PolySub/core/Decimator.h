#pragma once

// Half-band decimators from the oversampled voice sum to the host rate (R-E1). Coefficients: equiripple
// half-band designs for the worst case of 44.1 kHz. Pass band flat within 0.001 dB up to 18 kHz, stop
// band from fs - 18 kHz to the end of the spectrum below -96 dB.

#include "Simd.h"

#include <array>
#include <cstring>

namespace polysub
{

/** One stage, stereo interleaved, 4 * NumCoefs - 1 taps. */
template <int NumCoefs>
class HalfBand
{
public:
    static constexpr int centre = 2 * NumCoefs - 1; ///< group delay of the filter in input samples
    static constexpr int maxOutput = 128;

    void reset() { std::memset(buffers, 0, sizeof(buffers)); }

    /** Reads 2 * numOut stereo frames and writes numOut (even). With `padded` the stage delays by one more
        input sample, which makes its delay a whole number of output samples. */
    void process(const float* in, float* out, int numOut, const std::array<float, static_cast<size_t>(NumCoefs)>& c, bool padded)
    {
        using simd::F4;
        for (int i = 0; i < numOut; ++i)
        {
            const float* frame = in + 4 * i;
            for (int phase = 0; phase < 2; ++phase)
            {
                float* dst = buffers[phase] + 2 * (history + i);
                dst[0] = frame[2 * phase];
                dst[1] = frame[2 * phase + 1];
            }
        }
        const float* centreTap = buffers[padded ? 0 : 1];
        const float* sideTaps = buffers[padded ? 1 : 0];
        // padded: y[n] = E[n - N]/2 + sum c_i (O[n - N + i] + O[n - N - 1 - i])
        // else:   y[n] = O[n - N]/2 + sum c_i (E[n - N + 1 + i] + E[n - N - i])
        const int shift = padded ? 0 : 1;
        for (int n = 0; n < numOut; n += 2)
        {
            const int at = history + n - NumCoefs;
            F4 acc = F4(0.5f) * F4::load(centreTap + 2 * at);
            for (int i = 0; i < NumCoefs; ++i)
                acc += F4(c[static_cast<size_t>(i)])
                       * (F4::load(sideTaps + 2 * (at + shift + i)) + F4::load(sideTaps + 2 * (at + shift - 1 - i)));
            acc.store(out + 2 * n);
        }
        for (auto& b : buffers)
            std::memmove(b, b + 2 * numOut, sizeof(float) * static_cast<size_t>(2 * history));
    }

private:
    static constexpr int history = 2 * NumCoefs + 2;
    float buffers[2][static_cast<size_t>(2 * (history + maxOutput + 2))] {};
};

class Decimator
{
public:
    void reset()
    {
        first.reset();
        second.reset();
    }

    /** Group delay in host samples, already a whole number. */
    static constexpr int latency(int oversampling) { return oversampling == 4 ? 19 : 16; }

    /** `in` holds oversampling * numOut stereo frames. numOut is a multiple of 4 up to 64. */
    void process(const float* in, float* out, int numOut, int oversampling)
    {
        static constexpr std::array<float, 16> main {
            3.170078805e-01f, -1.022540493e-01f, 5.743085158e-02f, -3.711969103e-02f,
            2.522535768e-02f, -1.738462768e-02f, 1.191939296e-02f, -8.028706502e-03f,
            5.260616621e-03f, -3.321985583e-03f, 2.001391066e-03f, -1.135978091e-03f,
            5.968483576e-04f, -2.823060786e-04f, 1.141657342e-04f, -3.620809134e-05f
        };
        static constexpr std::array<float, 7> coarse { 3.119260068e-01f,  -8.827684652e-02f, 3.783554515e-02f,
                                                       -1.590547066e-02f, 5.756147844e-03f,  -1.589634428e-03f,
                                                       2.610890307e-04f };
        if (oversampling == 4)
        {
            // 13 + 1 samples at 4 fs, then 31 at 2 fs: (7 + 31) / 2 = 19 host samples
            float half[2 * HalfBand<7>::maxOutput];
            first.process(in, half, 2 * numOut, coarse, true);
            second.process(half, out, numOut, main, false);
        }
        else
        {
            second.process(in, out, numOut, main, true); // (31 + 1) / 2 = 16
        }
    }

    /** Host samples after which the memory of a silent input is gone. */
    static constexpr int tail = 48;

private:
    HalfBand<7> first;
    HalfBand<16> second;
};

} // namespace polysub
