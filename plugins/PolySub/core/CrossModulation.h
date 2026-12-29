#pragma once

// Edges of the oscillators and the cross-modulation at audio rate, in continuous time (R-E4, R-E7).
//
// Pitch, pulse width and cutoff follow the source of the cross-modulation without a band limit: straight lines
// between jumps whose instants are known. Everything that jumps because of it is then band-limited where it is heard.

#include "BandLimit.h"
#include "MathUtil.h"
#include "VoiceKernel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace polysub
{
inline namespace POLYSUB_ISA
{

inline constexpr float toCycles = 1.0f / 4294967296.0f;
inline constexpr float maxIncrement = 0.45f * 4294967296.0f;
inline constexpr float log2MaxIncrement = 30.847996907f; // log2(0.45) + 32
inline constexpr float halfLn2 = 0.34657359f;
inline constexpr float twoPi = 2.0f * std::numbers::pi_v<float>;

/** The discontinuities of one signal during one sample: `t` samples before its end the signal jumps by `step` and
    its slope changes by `slope`. */
struct Trace
{
    static constexpr int capacity = ModulationCourse::maxPieces - 1;
    int count = 0;
    std::array<float, capacity> t {}, step {}, slope {};

    /** Keeps them in order, the latest first. */
    void add(float time, float height, float bend)
    {
        if (count == capacity || (height == 0 && bend == 0))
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

/** `value` and `slope` belong to the end of the sample. `bow`: see ModulationCourse. */
inline void setCourse(ModulationCourse& course, const Trace& trace, float value, float slope, float bow)
{
    course.count = trace.count + 1;
    float until = 0;
    for (int i = 0; i < course.count; ++i)
    {
        const auto k = static_cast<size_t>(i);
        const float time = i < trace.count ? trace.t[k] : 1.0f, length = time - until;
        const float before = value - slope * length;
        course.pieces[static_cast<size_t>(course.count - 1 - i)] = { time, until, before, value, bow * length * length };
        if (i < trace.count)
        {
            value = before - trace.step[k];
            slope -= trace.slope[k];
            until = time;
        }
    }
}
inline void setCourse(ModulationCourse& course, float from, float to, float bow)
{
    course.count = 1;
    course.pieces[0] = { 1.0f, 0.0f, from, to, bow };
}

/** How the source sets the increment of one oscillator. */
struct PitchModulation
{
    bool linear;
    float pitch, depth; ///< log2 of the increment without the source; octaves (linear: factor) per unit of the source
    float tracking;

    float tracked(float ideal) const { return ideal / (1.0f + tracking * ideal); }

    /** Increments while the source moves in a straight line. */
    struct Rates
    {
        float first, last, mean;
    };
    Rates rates(float s0, float s1) const
    {
        const float x0 = depth * s0, x1 = depth * s1;
        if (linear)
        {
            // Not std::minmax: its list version can stay a function of its own, which AC-N1.7 forbids.
            const float a = 1.0f + std::min(x0, x1), b = 1.0f + std::max(x0, x1);
            const float ideal = tracked(std::exp2(std::min(pitch, 40.0f)));
            const float factor = a >= 0 ? 0.5f * (a + b) : (b > 0 ? 0.5f * b * b / (b - a) : 0.0f);
            return { std::min(ideal * std::max(0.0f, 1.0f + x0), maxIncrement), std::min(ideal * std::max(0.0f, 1.0f + x1), maxIncrement),
                     std::min(ideal * factor, maxIncrement) };
        }
        // Half the span in units of e. It is not taken from the sums with the pitch, which are too coarse for it.
        const float x = halfLn2 * (x1 - x0);
        if (pitch + std::max(x0, x1) >= log2MaxIncrement || std::abs(x) > 2.0f)
            return { at(x0), at(x1), wideMean(x0, x1) };
        // The mean is the value in the middle times sinh(x) / x.
        alignas(16) float r[4];
        exp2(simd::four(pitch + x0, pitch + x1, pitch + 0.5f * (x0 + x1), 0.0f)).store(r);
        const float x2 = x * x;
        const float bulge = 1.0f + x2 * (1.0f / 6.0f + x2 * (1.0f / 120.0f + x2 * (1.0f / 5040.0f + x2 * (1.0f / 362880.0f))));
        return { tracked(r[0]), tracked(r[1]), tracked(r[2] * bulge) };
    }

    /** Those of the pieces of a course. Returns the mean of the whole sample. */
    float follow(const ModulationCourse& course, Rates* pieces) const
    {
        float sum = 0;
        for (int i = 0; i < course.count; ++i)
        {
            const auto& p = course.pieces[static_cast<size_t>(i)];
            pieces[i] = rates(p.from, p.to);
            sum += (p.begin - p.end) * pieces[i].mean;
        }
        return sum;
    }

private:
    /** Exponential modulation at one instant, x octaves from the pitch. */
    float at(float x) const { return tracked(std::exp2(std::min(pitch + x, log2MaxIncrement))); }

    /** The mean for a frequency that reaches its limit or moves by many octaves. */
    float wideMean(float x0, float x1) const
    {
        const float low = std::min(x0, x1), high = std::max(x0, x1);
        const float from = pitch + low, span = high - low;
        if (from >= log2MaxIncrement)
            return tracked(maxIncrement);
        // The part of the sample before the limit is reached
        const float part = pitch + high > log2MaxIncrement ? std::min((log2MaxIncrement - from) / span, 1.0f) : 1.0f;
        const float x = span * part * 2.0f * halfLn2;
        const float rising = std::exp2(from) * (x > 1.0e-3f ? std::expm1(x) / x : 1.0f + 0.5f * x);
        return tracked(rising * part + maxIncrement * (1.0f - part));
    }
};

/** How the source sets the duty cycle of one oscillator. */
struct WidthModulation
{
    float base, depth, lowest;
    float at(float s) const { return std::clamp(base + depth * s, lowest, 1.0f - lowest); }
};

/** A stretch of a sample in which the frequency and the duty cycle move without a jump. Times count backwards from
    the end of the sample, rates are in cycles per sample. */
struct Stretch
{
    float begin, end;
    float rate0, rate1;
    float duty0, duty1;
    float dutyBow = 0; ///< the duty cycle lies above its straight line by dutyBow u (1 - u)

    float rateSlope() const { return (rate1 - rate0) / (begin - end); }
};

/** Writes the corrections of one oscillator in one lane, for one sample that contains a discontinuity. */
class EdgeWriter
{
public:
    /** If there is a trace, it takes the discontinuities of the waveforms at full level, for what this oscillator
        modulates. */
    EdgeWriter(Ring& target, int samplePosition, int laneOfVoice, int waveBits, const WaveLevels& levels, bool isHigh,
               Trace* writtenTrace)
        : high(isHigh), ring(target), position(samplePosition), lane(laneOfVoice), waves(waveBits), level(levels),
          trace(writtenTrace)
    {
    }

    bool high;          ///< state of the pulse
    float wrapTime = 0; ///< of the last wrap
    bool wrapped = false;

    /** The pulse goes up or down. */
    void flip(float t)
    {
        high = !high;
        const float height = high ? 2.0f : -2.0f;
        addStep(ring, position, lane, t, height * level.pulse);
        if (trace != nullptr)
            trace->add(t, height, 0);
    }

    /** The phase runs from xa to xb (not wrapped). */
    void segment(float xa, float xb, const Stretch& s)
    {
        // With the frequency moving in a straight line, x(u) = xa + (xb - xa) u + c u (1 - u).
        const float length = s.begin - s.end;
        const float c = 0.5f * (s.rate0 - s.rate1) * length;
        const auto timeOf = [&](float u) { return unit(s.begin - u * length); };
        const auto rateOf = [&](float u) { return s.rate0 + (s.rate1 - s.rate0) * u; };
        if ((waves & WaveTri) != 0)
        {
            const auto corner = [&](float x)
            {
                const float u = crossing(xa - x, xb - x, c), t = timeOf(u), slope = -8.0f * rateOf(u);
                addTaps(ring, position, lane, residual(slopeResidual, t) * (slope * level.tri));
                if (trace != nullptr)
                    trace->add(t, 0, slope);
            };
            if (xa < 0.5f && xb >= 0.5f)
                corner(0.5f);
            if (xb >= 1.5f)
                corner(1.5f);
        }

        // The comparator of the pulse sees the phase above the duty cycle, which moves too.
        const float bow = c - s.dutyBow;
        if (xb < 1.0f)
        {
            if ((waves & WavePulse) != 0)
                compare(xa - s.duty0, xb - s.duty1, bow, s.begin, s.end);
            return;
        }
        const float wrap = crossing(xa - 1.0f, xb - 1.0f, c), rest = 1.0f - wrap;
        wrapTime = timeOf(wrap);
        wrapped = true;
        // Everything that happens at the wrap, once at the levels of the waveforms and once at full level
        float step = 0, fullStep = 0;
        if ((waves & WaveSaw) != 0)
        {
            step = -2.0f * level.saw;
            fullStep = -2.0f;
        }
        float duty = 0;
        if ((waves & WavePulse) != 0)
        {
            duty = s.duty0 + (s.duty1 - s.duty0) * wrap + s.dutyBow * wrap * rest;
            compare(xa - s.duty0, 1.0f - duty, bow * wrap * wrap, s.begin, wrapTime);
            if (!high && duty > 0.0f)
            {
                step += 2.0f * level.pulse;
                fullStep += 2.0f;
                high = true;
            }
        }
        const float slope = (waves & WaveTri) != 0 ? 8.0f * rateOf(wrap) : 0.0f;
        write(wrapTime, step, slope * level.tri, 0);
        if (trace != nullptr)
            trace->add(wrapTime, fullStep, slope);
        if ((waves & WavePulse) != 0)
            compare(-duty, xb - 1.0f - s.duty1, bow * rest * rest, wrapTime, s.end);
    }

    /** Between two stretches, with the phase x, the frequency and the duty cycle jump. */
    void jump(float x, const Stretch& before, const Stretch& after)
    {
        const float t = after.begin, rate = after.rate0 - before.rate1;
        const float rateSlope = after.rateSlope() - before.rateSlope();
        float slope = 0, fullSlope = 0, curvature = 0;
        const auto add = [&](float perCycle, float waveLevel)
        {
            slope += perCycle * waveLevel;
            fullSlope += perCycle;
        };
        if ((waves & WaveSaw) != 0)
            add(2.0f, level.saw);
        if ((waves & WaveTri) != 0)
            add(x < 0.5f ? 4.0f : -4.0f, level.tri);
        if ((waves & WaveSine) != 0)
        {
            add(twoPi * std::sin(twoPi * x), level.sine);
            curvature = level.sine * twoPi * twoPi * std::cos(twoPi * x)
                        * (after.rate0 * after.rate0 - before.rate1 * before.rate1);
        }
        write(t, 0, slope * rate, curvature + slope * rateSlope);
        if (trace != nullptr)
            trace->add(t, 0, fullSlope * rate);
        if ((waves & WavePulse) != 0 && (x < after.duty0) != high)
            flip(t);
    }

    /** Hard sync: the phase x (0..1) jumps to 0, `t` samples before the current one. */
    void reset(float x, float t, float rate, float duty)
    {
        float height = 0, fullHeight = 0, slope = 0, fullSlope = 0, curvature = 0;
        const auto add = [&](float step, float perCycle, float waveLevel)
        {
            height += step * waveLevel;
            fullHeight += step;
            slope += perCycle * waveLevel;
            fullSlope += perCycle;
        };
        if ((waves & WaveSaw) != 0)
            add(-2.0f * x, 0, level.saw);
        if ((waves & WaveTri) != 0)
            add(-2.0f + 4.0f * std::abs(x - 0.5f), x < 0.5f ? 0.0f : 8.0f, level.tri);
        if ((waves & WaveSine) != 0)
        {
            const float cosine = std::cos(twoPi * x);
            add(cosine - 1.0f, -twoPi * std::sin(twoPi * x), level.sine);
            curvature = level.sine * twoPi * twoPi * rate * rate * (1.0f - cosine);
        }
        if ((waves & WavePulse) != 0)
        {
            const bool now = duty > 0.0f;
            if (now != high)
                add(now ? 2.0f : -2.0f, 0, level.pulse);
            high = now;
        }
        write(t, height, slope * rate, curvature);
        if (trace != nullptr)
            trace->add(t, fullHeight, fullSlope * rate);
    }

private:
    static float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

    /** A step, a change of the slope and one of the curvature at the same instant. */
    void write(float t, float step, float slope, float curvature)
    {
        if (slope == 0 && curvature == 0)
        {
            if (step != 0)
                addStep(ring, position, lane, t, step);
            return;
        }
        Taps sum = residual(slopeResidual, t) * slope;
        if (step != 0)
            sum = sum + residual(stepResidual, t) * step;
        if (curvature != 0)
            sum = sum + residual(curveResidual, t) * curvature;
        addTaps(ring, position, lane, sum);
    }

    /** Where e0 + (e1 - e0) u + c u (1 - u) crosses zero, 0..1. */
    static float crossing(float e0, float e1, float c)
    {
        const float span = e1 - e0;
        if (span == 0)
            return 0;
        float u = unit(-e0 / span);
        if (c != 0)
            for (int i = 0; i < 2; ++i)
            {
                const float slope = span + c * (1.0f - 2.0f * u);
                if (slope != 0)
                    u = unit(u - (e0 + u * (span + c * (1.0f - u))) / slope);
            }
        return u;
    }

    /** The comparator of the pulse while the phase runs from e0 above the duty cycle to e1 above it. */
    void compare(float e0, float e1, float c, float begin, float end)
    {
        if ((e1 < 0) != high)
            flip(unit(begin + crossing(e0, e1, c) * (end - begin)));
    }

    Ring& ring;
    int position, lane, waves;
    const WaveLevels& level;
    Trace* trace;
};

/** An oscillator in one lane during one sample, while the source moves its pitch or its duty cycle. */
struct ModulatedSample
{
    const ModulationCourse& course;
    const PitchModulation* pitch; ///< null: `plain` holds the rate
    const PitchModulation::Rates* rates; ///< of the pieces of the course
    const WidthModulation* width; ///< null: `plain` holds the duty cycle
    Stretch plain;

    /** What follow() leaves behind. */
    struct End
    {
        float phase, rate, duty;
    };

    /** Writes the part of the sample from `begin` to `end`, starting with the phase x. If `phaseAfter` is not
        negative, it is the phase at the end, plus 1 if the oscillator has wrapped. */
    End follow(EdgeWriter& writer, float x, float begin, float end, float phaseAfter) const
    {
        Stretch before {};
        for (int k = 0; k < course.count; ++k)
        {
            const auto& piece = course.pieces[static_cast<size_t>(k)];
            const float b = std::min(begin, piece.begin), e = std::max(end, piece.end);
            if (b <= e)
                continue;
            const bool isWhole = b == piece.begin && e == piece.end;
            const float slope = isWhole ? 0.0f : (piece.to - piece.from) / (piece.begin - piece.end);
            const float s0 = piece.from + slope * (piece.begin - b), s1 = piece.to - slope * (e - piece.end);
            Stretch now = plain;
            now.begin = b;
            now.end = e;
            float mean = plain.rate0;
            if (pitch != nullptr)
            {
                const auto r = isWhole ? rates[k] : pitch->rates(s0, s1);
                now.rate0 = r.first * toCycles;
                now.rate1 = r.last * toCycles;
                mean = r.mean * toCycles;
            }
            if (width != nullptr)
            {
                now.duty0 = width->at(s0);
                now.duty1 = width->at(s1);
                now.dutyBow = width->depth * piece.bow;
            }
            if (before.begin > before.end)
                writer.jump(x, before, now);
            before = now;

            float next = x + mean * (b - e);
            const bool isLast = e <= end;
            if (phaseAfter >= 0)
            {
                // The integer phase decides whether the oscillator has wrapped.
                if (isLast)
                    next = std::max(phaseAfter - (writer.wrapped ? 1.0f : 0.0f), 0.0f);
                else if (phaseAfter < 1.0f)
                    next = std::min(next, 0.99999994f);
            }
            writer.segment(x, next, now);
            x = next >= 1.0f ? next - 1.0f : next;
            if (isLast)
                break;
        }
        return { x, before.rate1, before.duty1 };
    }
};

/** The filter coefficient g = tan(pi fc / fo) while the source moves the cutoff. A jump of the source is a jump of
    g, so g is treated like a waveform: exact between the jumps, and the jumps and corners are band-limited. */
class CutoffModulator
{
public:
    CutoffModulator(float lowestLog2, float highestLog2) : lowest(lowestLog2), highest(highestLog2) {}

    void load(const simd::Floats* state)
    {
        for (int slot = 0; slot < blepTaps - 1; ++slot)
            state[slot].store(ring[slot]);
        simd::Floats(0.0f).store(ring[blepTaps - 1]);
    }
    void store(simd::Floats* state, int position) const
    {
        for (int slot = 0; slot < blepTaps - 1; ++slot)
            state[slot] = simd::Floats::load(ring[(position + slot) & ringMask]);
    }
    /** The state of a filter that has not been modulated so far. */
    static void rest(simd::Floats* state, simd::Floats g)
    {
        for (int slot = 0; slot < blepTaps - 1; ++slot)
            state[slot] = slot < blepTaps / 2 ? g : simd::Floats(0.0f);
    }

    /** g for one sample. `base` is log2(fc / fo) without the source, `depth` in octaves; the source runs from `from`
        to `to`, and in the lanes of `jumps` through `courses`. */
    simd::Floats next(int position, simd::Floats base, simd::Floats depth, simd::Floats from, simd::Floats to, int jumps,
                  const std::array<ModulationCourse, simd::lanes>& courses)
    {
        using namespace simd;
        const Floats low(lowest), high(highest), a = base + depth * from, b = base + depth * to;
        const Floats now = tan(Floats(std::numbers::pi_v<float>) * exp2(clamp(b, low, high)));
        const int affected = jumps | moveMask(((a < high) ^ (b < high)) | ((a < low) ^ (b < low)));
        if (affected != 0)
        {
            alignas(32) float baseLane[simd::lanes], depthLane[simd::lanes], fromLane[simd::lanes], toLane[simd::lanes];
            base.store(baseLane);
            depth.store(depthLane);
            from.store(fromLane);
            to.store(toLane);
            for (int l = 0; l < lanes; ++l)
            {
                if ((affected & (1 << l)) == 0)
                    continue;
                if ((jumps & (1 << l)) != 0)
                    correct(position, l, baseLane[l], depthLane[l], courses[static_cast<size_t>(l)]);
                else
                {
                    ModulationCourse line;
                    setCourse(line, fromLane[l], toLane[l], 0);
                    correct(position, l, baseLane[l], depthLane[l], line);
                }
            }
        }
        // The kernel does not overshoot; the limit is for rounding.
        return max(passRing(ring, position, now), Floats(1.0e-6f));
    }

private:
    /** g at two cutoffs, and its slopes for cutoffs that move by so many octaves per sample. */
    struct Points
    {
        alignas(16) float g[4], slope[4];
    };
    Points at(float first, float firstSlope, float second, float secondSlope) const
    {
        using simd::F4;
        const F4 low(lowest), high(highest), x = simd::four(first, second, first, second);
        const F4 angle = F4(std::numbers::pi_v<float>) * exp2(min(max(x, low), high));
        const F4 g = tan(angle);
        const F4 slope = (F4(1.0f) + g * g) * angle * F4(2.0f * halfLn2) * simd::four(firstSlope, secondSlope, 0, 0);
        Points p;
        g.store(p.g);
        select((x < low) | (high < x), F4(0.0f), slope).store(p.slope);
        return p;
    }
    void add(int position, int lane, float t, float step, float slope)
    {
        const float time = std::clamp(t, 0.0f, 1.0f);
        addTaps(ring, position, lane, residual(softStepResidual, time) * step + residual(softSlopeResidual, time) * slope);
    }
    void correct(int position, int lane, float base, float depth, const ModulationCourse& course)
    {
        float before = 0, slopeBefore = 0;
        for (int k = 0; k < course.count; ++k)
        {
            const auto& piece = course.pieces[static_cast<size_t>(k)];
            const float length = piece.begin - piece.end;
            const float slope = length > 0 ? depth * (piece.to - piece.from) / length : 0.0f;
            const float x0 = base + depth * piece.from, x1 = base + depth * piece.to;
            if (k > 0)
            {
                const auto p = at(before, slopeBefore, x0, slope);
                add(position, lane, piece.begin, p.g[1] - p.g[0], p.slope[1] - p.slope[0]);
            }
            // Corners where the cutoff reaches or leaves its limits
            for (const float edge : { lowest, highest })
                if ((x0 < edge) != (x1 < edge))
                {
                    const bool enters = (edge == lowest) == (x1 > x0);
                    const float inside = at(edge, slope, edge, 0).slope[0];
                    add(position, lane, piece.begin - length * (edge - x0) / (x1 - x0), 0, enters ? inside : -inside);
                }
            before = x1;
            slopeBefore = slope;
        }
    }

    float lowest, highest;
    alignas(32) Ring ring;
};

} // namespace POLYSUB_ISA
} // namespace polysub
