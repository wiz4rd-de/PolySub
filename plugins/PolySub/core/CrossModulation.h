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

    /** Increment at one instant. */
    float at(float s) const
    {
        const float x = depth * s;
        if (linear)
            return std::min(tracked(std::exp2(std::min(pitch, 40.0f))) * std::max(0.0f, 1.0f + x), maxIncrement);
        return tracked(std::exp2(std::min(pitch + x, log2MaxIncrement)));
    }

    /** Mean increment while the source moves in a straight line from s0 to s1. */
    float mean(float s0, float s1) const
    {
        // Not std::minmax: its list version can stay a function of its own, which AC-N1.7 forbids.
        const float first = depth * s0, last = depth * s1;
        const float low = last < first ? last : first, high = last < first ? first : last;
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

    /** Mean increment of a whole sample. */
    float mean(const ModulationCourse& course) const
    {
        float sum = 0;
        for (int i = 0; i < course.count; ++i)
        {
            const auto& p = course.pieces[static_cast<size_t>(i)];
            if (p.begin > p.end)
                sum += (p.begin - p.end) * mean(p.from, p.to);
        }
        return sum;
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
    /** With `ring` null only the trace is written. The trace also takes the discontinuities, for what this
        oscillator modulates. */
    EdgeWriter(Ring* target, int samplePosition, int laneOfVoice, int waveBits, const WaveLevels& levels, bool isHigh,
               Trace* writtenTrace)
        : high(isHigh), ring(target), position(samplePosition), lane(laneOfVoice), waves(waveBits), level(levels),
          trace(writtenTrace)
    {
    }

    bool high;          ///< state of the pulse
    float wrapTime = 0; ///< of the last wrap
    bool wrapped = false;

    void step(float t, float height)
    {
        if (ring != nullptr)
            addStep(*ring, position, lane, t, height);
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
        const bool wraps = xb >= 1.0f;
        const float wrap = wraps ? crossing(xa - 1.0f, xb - 1.0f, c) : 1.0f;
        if (wraps)
        {
            wrapTime = timeOf(wrap);
            wrapped = true;
        }

        if ((waves & WaveSaw) != 0 && wraps)
            step(wrapTime, -2.0f * level.saw);

        if ((waves & WaveTri) != 0)
        {
            const auto corner = [&](float x)
            {
                const float u = crossing(xa - x, xb - x, c);
                bend(timeOf(u), -8.0f * rateOf(u) * level.tri);
            };
            if (xa < 0.5f && xb >= 0.5f)
                corner(0.5f);
            if (wraps)
            {
                bend(wrapTime, 8.0f * rateOf(wrap) * level.tri);
                if (xb >= 1.5f)
                    corner(1.5f);
            }
        }

        if ((waves & WavePulse) == 0)
            return;
        // The comparator sees the phase above the duty cycle, which moves too.
        const float bow = c - s.dutyBow;
        if (!wraps)
        {
            compare(xa - s.duty0, xb - s.duty1, bow, s.begin, s.end);
            return;
        }
        const float rest = 1.0f - wrap;
        const float duty = s.duty0 + (s.duty1 - s.duty0) * wrap + s.dutyBow * wrap * rest;
        compare(xa - s.duty0, 1.0f - duty, bow * wrap * wrap, s.begin, wrapTime);
        if (!high && duty > 0.0f)
        {
            step(wrapTime, 2.0f * level.pulse);
            high = true;
        }
        compare(-duty, xb - 1.0f - s.duty1, bow * rest * rest, wrapTime, s.end);
    }

    /** Between two stretches, with the phase x, the frequency and the duty cycle jump. */
    void jump(float x, const Stretch& before, const Stretch& after)
    {
        const float t = after.begin, rate = after.rate0 - before.rate1;
        const float rateSlope = after.rateSlope() - before.rateSlope();
        float slope = 0, curvature = 0;
        if ((waves & WaveSaw) != 0)
            slope += 2.0f * level.saw;
        if ((waves & WaveTri) != 0)
            slope += (x < 0.5f ? 4.0f : -4.0f) * level.tri;
        if ((waves & WaveSine) != 0)
        {
            slope += level.sine * twoPi * std::sin(twoPi * x);
            curvature = level.sine * twoPi * twoPi * std::cos(twoPi * x)
                        * (after.rate0 * after.rate0 - before.rate1 * before.rate1);
        }
        if (slope * rate != 0)
            bend(t, slope * rate);
        curvature += slope * rateSlope;
        if (curvature != 0 && ring != nullptr)
            addCurve(*ring, position, lane, t, curvature);
        if ((waves & WavePulse) != 0 && (x < after.duty0) != high)
        {
            high = !high;
            step(t, high ? 2.0f * level.pulse : -2.0f * level.pulse);
        }
    }

    /** Hard sync: the phase x (0..1) jumps to 0, `t` samples before the current one. */
    void reset(float x, float t, float rate, float duty)
    {
        float height = 0, slope = 0;
        if ((waves & WaveSaw) != 0)
            height += level.saw * (-2.0f * x);
        if ((waves & WaveTri) != 0)
        {
            height += level.tri * (-2.0f + 4.0f * std::abs(x - 0.5f));
            slope += x < 0.5f ? 0.0f : level.tri * 8.0f;
        }
        if ((waves & WaveSine) != 0)
        {
            height += level.sine * (std::cos(twoPi * x) - 1.0f);
            slope -= level.sine * (twoPi * std::sin(twoPi * x));
            if (ring != nullptr)
                addCurve(*ring, position, lane, t,
                         level.sine * twoPi * twoPi * rate * rate * (1.0f - std::cos(twoPi * x)));
        }
        if ((waves & WavePulse) != 0)
        {
            const bool now = duty > 0.0f;
            if (now != high)
                height += level.pulse * (now ? 2.0f : -2.0f);
            high = now;
        }
        if (height != 0)
            step(t, height);
        if (slope != 0)
            bend(t, slope * rate);
    }

private:
    static float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

    void bend(float t, float slope)
    {
        if (ring != nullptr)
            addSlope(*ring, position, lane, t, slope);
        if (trace != nullptr)
            trace->add(t, 0, slope);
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
        const bool now = e1 < 0;
        if (now == high)
            return;
        step(unit(begin + crossing(e0, e1, c) * (end - begin)), now ? 2.0f * level.pulse : -2.0f * level.pulse);
        high = now;
    }

    Ring* ring;
    int position, lane, waves;
    const WaveLevels& level;
    Trace* trace;
};

/** An oscillator in one lane during one sample, while the source moves its pitch or its duty cycle. */
struct ModulatedSample
{
    const ModulationCourse& course;
    const PitchModulation* pitch; ///< null: `plain` holds the rate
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
            const float slope = (piece.to - piece.from) / (piece.begin - piece.end);
            const float s0 = piece.from + slope * (piece.begin - b), s1 = piece.to - slope * (e - piece.end);
            Stretch now = plain;
            now.begin = b;
            now.end = e;
            float mean = plain.rate0;
            if (pitch != nullptr)
            {
                now.rate0 = pitch->at(s0) * toCycles;
                now.rate1 = pitch->at(s1) * toCycles;
                mean = pitch->mean(s0, s1) * toCycles;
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
    struct Point
    {
        float g, slope;
    };
    /** At the cutoff `log2`, which moves by `slope` octaves per sample. */
    Point at(float log2, float slope) const
    {
        const float clamped = std::clamp(log2, lowest, highest);
        const float angle = std::numbers::pi_v<float> * std::exp2(clamped);
        const float g = std::tan(angle);
        return { g, clamped == log2 ? (1.0f + g * g) * angle * 2.0f * halfLn2 * slope : 0.0f };
    }
    void correct(int position, int lane, float base, float depth, const ModulationCourse& course)
    {
        const auto add = [&](float t, float step, float slope)
        {
            const float time = std::clamp(t, 0.0f, 1.0f);
            if (step != 0)
                addResidual(softStepResidual, ring, position, lane, time, step);
            if (slope != 0)
                addResidual(softSlopeResidual, ring, position, lane, time, slope);
        };
        Point before {};
        for (int k = 0; k < course.count; ++k)
        {
            const auto& piece = course.pieces[static_cast<size_t>(k)];
            const float length = piece.begin - piece.end;
            const float slope = length > 0 ? depth * (piece.to - piece.from) / length : 0.0f;
            const float x0 = base + depth * piece.from, x1 = base + depth * piece.to;
            if (k > 0)
            {
                const Point after = at(x0, slope);
                add(piece.begin, after.g - before.g, after.slope - before.slope);
            }
            // Corners where the cutoff reaches or leaves its limits
            for (const float edge : { lowest, highest })
                if ((x0 < edge) != (x1 < edge))
                {
                    const bool enters = (edge == lowest) == (x1 > x0);
                    const float inside = at(edge, slope).slope;
                    add(piece.begin - length * (edge - x0) / (x1 - x0), 0, enters ? inside : -inside);
                }
            before = at(x1, slope);
        }
    }

    float lowest, highest;
    alignas(32) Ring ring;
};

} // namespace POLYSUB_ISA
} // namespace polysub
