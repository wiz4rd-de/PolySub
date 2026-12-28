#pragma once

// The limiter at the output (R-E19): keeps the sound below the ceiling by turning it down in time, where a
// clamp would cut the peaks off. Without peaks above the ceiling it only delays, sample for sample.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace polysub
{

class Limiter
{
public:
    static constexpr float ceiling = 0.966f; ///< -0.3 dBFS
    static constexpr double lookaheadSeconds = 0.001, releaseSeconds = 0.2;

    /** Delay in samples. */
    static int latency(double sampleRate)
    {
        return std::clamp(static_cast<int>(std::lround(lookaheadSeconds * sampleRate)), 1, maxLength - 1);
    }

    void prepare(double sampleRate)
    {
        length = latency(sampleRate) + 1;
        release = 1.0 - std::exp(-1.0 / (releaseSeconds * sampleRate));
        reset();
    }

    void reset()
    {
        line.fill(0);
        gains.fill(1);
        at = 0;
        head = queued = 0;
        now = 0;
        held = 1;
        sum = length;
        numReduced = 0;
        lowest = 1;
    }

    /** Stereo interleaved, in place. Both channels get the same gain, so that the image stands still. */
    void process(float* audio, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float left = audio[2 * i], right = audio[2 * i + 1];
            const float peak = std::max(std::abs(left), std::abs(right));
            const double needed = smallestNeeded(peak > ceiling ? static_cast<double>(ceiling / peak) : 1.0);

            // Down at once, up slowly. The average below turns the step down into a ramp that ends when the
            // peak comes out of the delay line: every value in it already allows for that peak.
            held = needed < held ? needed : held + (needed - held) * release;
            if (needed >= 1.0 && held > 0.99999)
                held = 1.0;

            double& oldest = gains[static_cast<size_t>(at)];
            numReduced += (held < 1.0 ? 1 : 0) - (oldest < 1.0 ? 1 : 0);
            sum = numReduced == 0 ? length : sum + held - oldest;
            oldest = held;

            line[static_cast<size_t>(2 * at)] = left;
            line[static_cast<size_t>(2 * at + 1)] = right;
            at = at + 1 == length ? 0 : at + 1;
            const auto gain = numReduced == 0 ? 1.0f : static_cast<float>(sum / length);
            lowest = std::min(lowest, gain);
            audio[2 * i] = gain * line[static_cast<size_t>(2 * at)];
            audio[2 * i + 1] = gain * line[static_cast<size_t>(2 * at + 1)];
        }
    }

    /** The lowest gain since the last call. */
    float takeLowestGain()
    {
        const float g = lowest;
        lowest = 1;
        return g;
    }

private:
    static constexpr int maxLength = 256;

    /** The smallest of the last `length` values, from a queue of candidates in rising order. */
    double smallestNeeded(double value)
    {
        const auto place = [this](int i) { return static_cast<size_t>((head + i) % maxLength); };
        if (queued > 0 && now - queue[place(0)].time >= static_cast<std::uint32_t>(length))
        {
            head = (head + 1) % maxLength;
            --queued;
        }
        while (queued > 0 && queue[place(queued - 1)].value >= value)
            --queued;
        queue[place(queued++)] = { value, now++ };
        return queue[place(0)].value;
    }

    struct Candidate
    {
        double value = 1;
        std::uint32_t time = 0;
    };

    std::array<float, 2 * maxLength> line {};
    std::array<double, maxLength> gains {}; ///< the last `length` values of `held`
    std::array<Candidate, maxLength> queue {};
    int length = 49;
    int at = 0; ///< oldest sample in `line`, next to be written
    int head = 0, queued = 0;
    std::uint32_t now = 0; ///< counts samples and may wrap
    double release = 0;
    double held = 1, sum = 49;
    int numReduced = 0;
    float lowest = 1;
};

} // namespace polysub
