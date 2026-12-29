#include "Graphs.h"

#include <algorithm>
#include <cmath>
#include <utility>

using namespace polysub;

namespace graphs
{
namespace
{
constexpr double referenceWidth = 588, largestScale = 76, plateau = 90, margin = 8;

juce::Path through(const std::vector<juce::Point<float>>& points)
{
    juce::Path p;
    p.preallocateSpace(3 * static_cast<int>(points.size()) + 3);
    p.startNewSubPath(points.front());
    for (size_t i = 1; i < points.size(); ++i)
        p.lineTo(points[i]);
    return p;
}

juce::Point<float> point(double x, double y) { return { static_cast<float>(x), static_cast<float>(y) }; }

/** Scale of a waveform drawing that shows -1 to `highest`. */
struct WaveScale
{
    double zero, reach; ///< zero line from the top, and height of 1
    WaveScale(float height, double highest)
        : zero((0.08 + 0.84 * highest / (1 + highest)) * static_cast<double>(height)), reach(0.84 / (1 + highest) * static_cast<double>(height))
    {
    }
};

/** Samples f(0..1) -> -1..highest over the width. */
template <typename F>
juce::Path wave(float width, float height, F&& f, double highest = 1)
{
    const int n = juce::jmax(2, static_cast<int>(2 * width));
    const WaveScale scale(height, highest);
    std::vector<juce::Point<float>> points;
    points.reserve(static_cast<size_t>(n) + 1);
    for (int i = 0; i <= n; ++i)
    {
        const double u = static_cast<double>(i) / n;
        points.push_back(point(u * static_cast<double>(width), scale.zero - scale.reach * f(u)));
    }
    return through(points);
}

double fraction(double x) { return x - std::floor(x); }

/** The values that Random, Noise and Sample show; fixed, so that the picture stands still. */
double pictureValue(int step)
{
    constexpr double values[] = { 0.35, -0.6, 0.85, -0.15, 0.55, -0.9, 0.1, 0.7, -0.4, 0.95, -0.7, 0.25, -0.05 };
    return values[static_cast<size_t>(step) % std::size(values)];
}

double oscillatorShape(lp::OscField waveform, double p, double duty)
{
    switch (waveform)
    {
        case lp::OscSaw: return 2 * p - 1;
        case lp::OscPulse: return p < duty ? 1 : -1;
        case lp::OscTri: return 1 - 4 * std::abs(p - 0.5);
        default: return -std::cos(juce::MathConstants<double>::twoPi * p);
    }
}

double duty(const PositionSource& v, int layer, int oscillator, double modulation = 0)
{
    const double most = oscStyle(v.choice(layerParam(layer, lp::osc(oscillator, lp::OscStyle)))).pwMax;
    const double width = v.value(layerParam(layer, lp::osc(oscillator, lp::OscPw))) + modulation;
    return std::clamp(0.5 + (most - 0.5) * width, 1 - most, most);
}
} // namespace

// ================================================================================================
// Envelope
// ================================================================================================

EnvelopeShape::EnvelopeShape(const PositionSource& v, int layer, int envelope, int styleShown, double width, double height,
                             std::optional<double> scale)
    : style(styleShown), axis(LevelAxis::forHeight(height))
{
    const auto at = [&](lp::EnvField f) { return layerParam(layer, lp::env(envelope, f)); };
    amp = v.value(at(lp::EnvAmp));
    init = v.value(at(lp::EnvInit));
    sustain = v.value(at(lp::EnvSustain));
    const bool hasPlateau = v.choice(at(lp::EnvMode)) != 2; // DADR has none
    const std::array<double, 4> roots { std::cbrt(v.value(at(lp::EnvDelay))), std::cbrt(envAttackTime(style, v.position(at(lp::EnvAttack)))),
                                        std::cbrt(envDecayTime(style, v.position(at(lp::EnvDecay)))),
                                        std::cbrt(envDecayTime(style, v.position(at(lp::EnvRelease)))) };
    const double sum = roots[0] + roots[1] + roots[2] + roots[3];
    const double proportion = width / referenceWidth;
    const double hold = hasPlateau ? plateau * proportion : 0;
    c = scale ? *scale : std::min(largestScale * proportion, (width - 2 * margin - hold) / sum);
    x[0] = margin;
    x[1] = x[0] + c * roots[0];
    x[2] = x[1] + c * roots[1];
    x[3] = x[2] + c * roots[2];
    x[4] = x[3] + hold;
    x[5] = x[4] + c * roots[3];
}

juce::Point<double> EnvelopeShape::handle(int h) const
{
    switch (h)
    {
        case Start: return { x[1], axis.y(out(0)) };
        case Peak: return { x[2], axis.y(out(1)) };
        case Corner: return { x[3], axis.y(out(sustain)) };
        default: return { x[5], axis.y(out(0)) };
    }
}

double EnvelopeShape::segmentStart(int h) const { return x[h == End ? 4u : static_cast<size_t>(h)]; }

double EnvelopeShape::limit(int h) const
{
    const double longest = h == Start ? paramInfo(lp::env(0, lp::EnvDelay)).valueAt(1)
                                      : (h == Peak ? envAttackTime(style, 1) : envDecayTime(style, 1));
    return segmentStart(h) + c * std::cbrt(longest);
}

double EnvelopeShape::secondsFor(double width) const
{
    const double root = std::max(0.0, width) / c;
    return root * root * root;
}

juce::Path EnvelopeShape::line() const
{
    constexpr int n = 24;
    std::vector<juce::Point<float>> points;
    points.reserve(3 * n + 5);
    const auto add = [&](double px, double level) { points.push_back(point(px, axis.y(out(level)))); };
    add(x[0], 0);
    add(x[1], 0);
    const double target = envAttackTarget(style);
    for (int i = 1; i <= n; ++i)
    {
        const double u = static_cast<double>(i) / n;
        add(x[1] + u * (x[2] - x[1]), target > 0 ? target * (1 - std::pow((target - 1) / target, u)) : u);
    }
    for (int i = 1; i <= n; ++i)
    {
        const double u = static_cast<double>(i) / n;
        add(x[2] + u * (x[3] - x[2]), sustain + (1 - sustain) * std::exp(-5 * u));
    }
    add(x[3], sustain);
    add(x[4], sustain);
    for (int i = 1; i <= n; ++i)
    {
        const double u = static_cast<double>(i) / n;
        add(x[4] + u * (x[5] - x[4]), sustain * std::exp(-5 * u));
    }
    add(x[5], 0);
    return through(points);
}

// ================================================================================================
// Filter
// ================================================================================================

double frequencyPlace(double hz) { return std::log(hz / lowestHz) / std::log(highestHz / lowestHz); }

double responseDb(const PositionSource& v, int layer, int style, double hz)
{
    const auto at = [layer](int local) { return layerParam(layer, local); };
    double magnitude =
        filterMagnitude(style, v.choice(at(lp::fltMode)), v.value(at(lp::fltCutoff)), v.value(at(lp::fltReso)), hz)
        * highpassMagnitude(v.choice(at(lp::hpfMode)) == 1, v.value(at(lp::hpfCutoff)), v.value(at(lp::hpfReso)), hz);
    if (const int step = v.choice(at(lp::hpfJ6Step)); step > 0)
        magnitude *= highpassMagnitude(false, j6HighpassCutoff(step), 0, hz);
    return 20 * std::log10(std::max(magnitude, 1.0e-9));
}

juce::Path response(const PositionSource& v, int layer, int style, float width, float height)
{
    const int n = juce::jmax(2, static_cast<int>(width));
    std::vector<juce::Point<float>> points;
    points.reserve(static_cast<size_t>(n) + 1);
    for (int i = 0; i <= n; ++i)
    {
        const double u = static_cast<double>(i) / n;
        const double db = std::clamp(responseDb(v, layer, style, lowestHz * std::pow(highestHz / lowestHz, u)), lowestDb, highestDb);
        points.push_back(point(u * static_cast<double>(width), static_cast<double>(height) * (highestDb - db) / (highestDb - lowestDb)));
    }
    return through(points);
}

// ================================================================================================
// LFO, oscillator, cross-modulation
// ================================================================================================

juce::Path lfoWave(int style, int kind, double cycles, double level, double startPhase, float width, float height)
{
    constexpr int random = 5, noise = 6;
    const double peak = lfoPeak(style, kind);
    return wave(width, height,
                [=](double u)
                {
                    const double t = u * cycles + startPhase;
                    if (kind == noise)
                        return level * pictureValue(static_cast<int>(12 * t));
                    if (kind >= random)
                        return level * pictureValue(static_cast<int>(t) + (kind == random ? 0 : 5));
                    return level * lfoShape(kind, fraction(t), peak);
                },
                juce::jmax(1.0, peak));
}

float lfoZeroLine(int style, int kind, float height)
{
    return static_cast<float>(WaveScale(height, juce::jmax(1.0, lfoPeak(style, kind))).zero);
}

juce::Path oscillatorWave(const PositionSource& v, int layer, int oscillator, float width, float height)
{
    const auto& levels = oscStyle(v.choice(layerParam(layer, lp::osc(oscillator, lp::OscStyle)))).levels;
    std::vector<std::pair<lp::OscField, float>> on;
    for (const auto& w : { std::pair { lp::OscSaw, levels.saw }, { lp::OscPulse, levels.pulse }, { lp::OscTri, levels.tri }, { lp::OscSine, levels.sine } })
        if (v.on(layerParam(layer, lp::osc(oscillator, w.first))))
            on.push_back(w);
    const double d = duty(v, layer, oscillator);
    // The sound adds them up at the level of each (R-E4); the drawing is scaled so that it always fits.
    const double most = static_cast<double>(levels.loudest()) * static_cast<double>(on.size());
    return wave(width, height,
                [&](double u)
                {
                    double sum = 0;
                    for (const auto& [w, level] : on)
                        sum += static_cast<double>(level) * oscillatorShape(w, fraction(2 * u), d);
                    return on.empty() ? 0.0 : sum / most;
                });
}

juce::Path crossModulatedWave(const PositionSource& v, int layer, float width, float height)
{
    const auto at = [layer](int local) { return layerParam(layer, local); };
    lp::OscField shape = lp::OscSine;
    for (const auto w : { lp::OscSaw, lp::OscSine, lp::OscTri, lp::OscPulse }) // the last one that is on counts
        if (v.on(at(lp::osc(0, w))))
            shape = w;
    const double sign = v.on(at(lp::xmodInvert)) ? -1 : 1, amount = v.value(at(lp::xmodOscAmt)) * sign;
    // Four octaves are drawn as one and a half, so that the cycles stay visible.
    const double octaves = 0.375 * crossModOctaves(v.choice(at(lp::osc(0, lp::OscStyle))), std::abs(amount)) * sign;
    const bool pitch = v.on(at(lp::xmodToOsc1)), width1 = v.on(at(lp::xmodToPw1));
    double phase = 0, last = 0;
    return wave(width, height,
                [&](double u)
                {
                    const double sine = std::sin(juce::MathConstants<double>::twoPi * 2 * u), s = amount * sine;
                    phase += 5 * (u - last) * (pitch ? std::exp2(octaves * sine) : 1.0);
                    last = u;
                    return oscillatorShape(shape, fraction(phase), duty(v, layer, 0, width1 ? s : 0));
                });
}

// ================================================================================================
// Delay, depth curve
// ================================================================================================

std::vector<Repeat> repeats(const PositionSource& v, int layer, double tempo)
{
    const auto at = [layer](int local) { return layerParam(layer, local); };
    const double time = delaySeconds(v.on(at(lp::dlySync)), v.value(at(lp::dlyTime)), v.choice(at(lp::dlyNote)), v.choice(at(lp::dlyFeel)), tempo);
    const double feedback = v.value(at(lp::dlyFeedback)) / 100, decay = v.value(at(lp::dlyDecay));
    std::vector<Repeat> list { { 0, 1, 1 } };
    double level = v.value(at(lp::dlyMix));
    for (int i = 1; i * time <= repeatsShown && level >= 0.015 && i <= 400; ++i)
    {
        list.push_back({ i * time, level, std::pow(1 - 0.6 * decay, i) });
        level *= feedback;
    }
    return list;
}

juce::Path depthCurve(int curve, float width, float height)
{
    constexpr int n = 40;
    std::vector<juce::Point<float>> points;
    for (int i = 0; i <= n; ++i)
    {
        const double u = static_cast<double>(i) / n;
        points.push_back(point(u * static_cast<double>(width), static_cast<double>(height) * (1 - curvePow(u, curve))));
    }
    return through(points);
}

} // namespace graphs
