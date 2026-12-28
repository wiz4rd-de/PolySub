#pragma once

// The shapes of the drawings (R-U10, R-U11), computed from parameters with the laws of the engine.
// Nothing here draws; coordinates are pixels inside an area that starts at 0, 0.

#include "Format.h"
#include "Styles.h"

#include <juce_graphics/juce_graphics.h>

#include <array>
#include <optional>
#include <vector>

namespace graphs
{

// ---- Envelope ----------------------------------------------------------------------------------------------------
/** Output axis: 1 at `top`, 0 at `base`, -1 at `bottom`. */
struct LevelAxis
{
    double top = 0, base = 0, bottom = 0;
    static LevelAxis forHeight(double height) { return { 0.1 * height, 0.7 * height, 0.92 * height }; }
    double y(double output) const { return output >= 0 ? base - output * (base - top) : base - output * (bottom - base); }
    double output(double y) const { return y <= base ? (base - y) / (base - top) : -(y - base) / (bottom - base); }
};

struct EnvelopeShape
{
    enum Handle
    {
        Start,
        Peak,
        Corner,
        End,
        numHandles
    };

    /** `scale`: px per cube root of a second, or nothing to fit the shape into the width. */
    EnvelopeShape(const polysub::PositionSource& values, int layer, int envelope, int style, double width, double height,
                  std::optional<double> scale = {});

    juce::Point<double> handle(int h) const;
    /** Where the segment of a handle begins. */
    double segmentStart(int h) const;
    /** Where the segment of a handle ends when its time is at position 1. */
    double limit(int h) const;
    double secondsFor(double width) const;
    juce::Path line() const;

    int style;
    double c = 0;
    LevelAxis axis;
    std::array<double, 6> x {}; ///< begin, end of delay, attack, decay, sustain, release
    double amp = 1, init = 0, sustain = 1;

private:
    double out(double level) const { return amp * (level * (1 + init) - init); }
};

// ---- Filter --------------------------------------------------------------------------------------------------------
inline constexpr double lowestHz = 20, highestHz = 20000, lowestDb = -48, highestDb = 24;
/** 0..1 across the width. */
double frequencyPlace(double hz);
/** High-pass and filter in series, computed with `style`. */
double responseDb(const polysub::PositionSource& values, int layer, int style, double hz);
juce::Path response(const polysub::PositionSource& values, int layer, int style, float width, float height);

// ---- LFO, oscillator, cross-modulation ------------------------------------------------------------------------------
/** `style` decides whether the waveform swings around the zero line or stands on it (R-E12). */
juce::Path lfoWave(int style, int wave, double cycles, double level, double startPhase, float width, float height);
/** Height of the zero line in that drawing, from the top. */
float lfoZeroLine(int style, int wave, float height);
juce::Path oscillatorWave(const polysub::PositionSource& values, int layer, int oscillator, float width, float height);
juce::Path crossModulatedWave(const polysub::PositionSource& values, int layer, float width, float height);

// ---- Delay ------------------------------------------------------------------------------------------------------------
struct Repeat
{
    double seconds, level, brightness; ///< brightness 1: like the direct sound
};
inline constexpr double repeatsShown = 2.5; ///< seconds
std::vector<Repeat> repeats(const polysub::PositionSource& values, int layer, double tempo);

// ---- Depth curve ------------------------------------------------------------------------------------------------------
juce::Path depthCurve(int curve, float width, float height);

} // namespace graphs
