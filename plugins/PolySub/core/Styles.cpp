#include "Styles.h"

#include <algorithm>
#include <complex>
#include <numbers>

namespace polysub
{

namespace
{
constexpr double pi = std::numbers::pi;

double expLaw(double a, double b, double x) { return a * std::pow(b / a, x); }
double expPos(double a, double b, double v) { return v <= a ? 0.0 : std::log(v / a) / std::log(b / a); }
double powLaw(double p, double a, double b, double x) { return a + (b - a) * std::pow(x, p); }
double powPos(double p, double a, double b, double v) { return v <= a ? 0.0 : std::pow((v - a) / (b - a), 1.0 / p); }
double unit(double x) { return std::clamp(x, 0.0, 1.0); }

constexpr double p5Exponent = 0.73;
double p5Time(double x) { return 0.001 * std::pow(30000.0, std::pow(x, p5Exponent)); }
double p5Position(double t)
{
    return t <= 0.001 ? 0.0 : std::pow(std::log(t / 0.001) / std::log(30000.0), 1.0 / p5Exponent);
}

struct TimeLaw
{
    char kind; // 'e' = EXP, 'p' = POW(2), '5' = the P5 law
    double a, b;
    double at(double x) const
    {
        return kind == 'e' ? expLaw(a, b, x) : (kind == 'p' ? powLaw(2, a, b, x) : p5Time(x));
    }
    double pos(double v) const
    {
        return unit(kind == 'e' ? expPos(a, b, v) : (kind == 'p' ? powPos(2, a, b, v) : p5Position(v)));
    }
    double longest() const { return kind == '5' ? 30.0 : b; }
};

constexpr TimeLaw attackLaws[numStyles] = { { 'e', 0.001, 6 },   { 'p', 0.001, 3 },  { '5', 0, 0 },
                                            { 'e', 0.0017, 25 }, { 'e', 0.001, 16 }, { 'e', 0.001, 1 },
                                            { 'e', 0.001, 10 },  { 'e', 0.001, 15 }, { 'e', 0.001, 5 } };
constexpr TimeLaw decayLaws[numStyles] = { { 'e', 0.001, 12 }, { 'p', 0.002, 12 }, { '5', 0, 0 },
                                           { 'e', 0.006, 85 }, { 'e', 0.001, 90 }, { 'e', 0.01, 10 },
                                           { 'e', 0.002, 20 }, { 'e', 0.001, 15 }, { 'e', 0.005, 10 } };

/** Limit of a modulated time in seconds: every style can double its longest time. */
double limitOf(const TimeLaw& law) { return std::max(60.0, 2 * law.longest()); }

struct RateLaw
{
    double a, b;
};
// J8: 30 Hz at the top, 9.8 octaves down to the bottom. M12: one cycle in 30 s at the bottom.
const RateLaw rateLaws[numStyles] = { { 30.0 * std::pow(2.0, -9.8), 30 }, { 0.3, 20 },      { 0.04, 20 },
                                      { 0.1, 20 },                        { 1.0 / 30, 25 }, { 0.2, 200 },
                                      { 0.1, 100 },                       { 0.033, 50 },    { 0.1, 200 } };
constexpr double lfoDelayMax[numStyles] = { 4, 2, 5, 5, 5, 5, 5, 8, 5 };

/** Course of the LFO delay as fractions of the set time. */
struct DelayLaw
{
    double silent, fade;
    double longestFade; ///< in seconds
};
constexpr DelayLaw untilFull = { 0.25, 0.75, 1.0e9 };
// The set time is the silent part in J8, J6 and P6. The fade-ins are estimates from the circuits: a ramp at constant
// speed that opens the LFO after its zero crossing (J8, J6), and a small capacitor behind a comparator (P6).
constexpr DelayLaw lfoDelayLaws[numStyles] = { { 1, 1, 1.0e9 }, { 1, 0.5, 1.0e9 }, untilFull, untilFull,        untilFull,
                                               untilFull,       untilFull,         { 1, 1, 0.15 }, untilFull };

/** Highest value of the sawtooths and the square of the LFO where they start at 0, with the triangle at -1 to +1.
    The circuits give 0 to +10 V against +-5 V (P5), 0 to +5 V against +-2.5 V (MM), and the same peak (OB). */
constexpr double lfoPeaks[numStyles] = { 0, 0, 2, 1, 0, 0, 2, 0, 0 };

constexpr std::array<double, 5> scaled(double s, double a0, double a1, double a2, double a3, double a4)
{
    return { s * a0, s * a1, s * a2, s * a3, s * a4 };
}

constexpr std::array<std::array<double, 5>, numFilterModes> weights { {
    scaled(1, 0, 1, 0, 0, 0),       // LP1
    scaled(1, 0, 0, 1, 0, 0),       // LP2
    scaled(1, 0, 0, 0, 1, 0),       // LP3
    scaled(1, 0, 0, 0, 0, 1),       // LP4
    scaled(1, 1, -1, 0, 0, 0),      // HP1
    scaled(1, 1, -2, 1, 0, 0),      // HP2
    scaled(1, 1, -3, 3, -1, 0),     // HP3
    scaled(2, 0, 1, -1, 0, 0),      // BP2
    scaled(4, 0, 0, 1, -2, 1),      // BP4
    scaled(1, 1, -2, 2, 0, 0),      // Notch
    scaled(1, 1, -6, 12, -8, 0),    // Phase
    scaled(2.6, 0, 1, -2, 1, 0),    // HP2+LP1
    scaled(3.08, 0, 1, -3, 3, -1),  // HP3+LP1
    scaled(1, 0, 1, -2, 2, 0),      // Notch+LP1
    scaled(1, 0, 1, -6, 12, -8),    // Phase+LP1
} };

/** The Matrix-12 mixes the all-pass with the dry signal in equal parts: 100 kOhm over its summing resistors of 100,
    33.2, 16.5 and 24.9 kOhm. That leaves nothing at 0 Hz and at sqrt(3) times the cutoff. */
constexpr std::array<double, 5> matrixPhase = scaled(1, 1, -3, 6, -4, 0);
constexpr std::array<double, 5> matrixPhaseLP1 = scaled(1, 0, 1, -3, 6, -4);
} // namespace

const StyleTexts& styleTexts(int style)
{
    static constexpr StyleTexts texts[numStyles] = {
        { "J8", "Roland Jupiter-8", "Jupiter-8", "Stable VCOs with a little drift",
          "Rings but never howls, 4-pole with a 2-pole tap", "Fast and snappy", "Slow to fast, long delay",
          "Never self-oscillates" },
        { "J6", "Roland Juno-6/60", "Juno-6/60", "Perfectly stable DCO, sub locked to the oscillator",
          "4-pole, self-oscillates cleanly", "Soft slider law", "Musical range, short delay",
          "Self-oscillates near the top" },
        { "P5", "Sequential Prophet-5", "Prophet-5", "Lively VCOs", "4-pole, thins the bass as resonance rises",
          "Very wide time range", "Slow to fast", "Self-oscillates from 70 %" },
        { "OB", "Oberheim OB-Xa", "OB-Xa", "Loosely tuned VCOs, wide and fat",
          "2-pole that gets louder with resonance, or 4-pole", "Punchy", "Slow to fast",
          "4-pole oscillates from 93 %" },
        { "M12", "Oberheim Matrix-12", "Matrix-12", "Auto-tuned VCOs, nearly perfect pitch",
          "4-pole core with all 15 modes, clean", "Computed, with a straight attack", "Computed, very even",
          "8 modes oscillate at the very top" },
        { "CS", "Yamaha CS-80", "CS-80", "Individually tuned voices, clearly uneven",
          "Gentle 2-pole, resonance never takes over", "Short attacks, long decays", "Fast, reaches a growl",
          "Never self-oscillates" },
        { "MM", "Moog Memorymoog", "Memorymoog", "Drifting VCOs, strong low end", "Ladder, saturates when driven",
          "Slow and heavy when you want it", "Reaches the audio range", "Self-oscillates from 80 %" },
        { "P6", "Korg Polysix", "Polysix", "Steady VCO, pulse can close completely",
          "Bright 4-pole, self-oscillates", "Even time range", "Very slow to fast, longest delay",
          "Self-oscillates from 78 %" },
        { "PS", "Korg PS-3300", "PS-3300", "Divider oscillators, octaves locked in phase",
          "2-pole with a rough peak, no self-oscillation", "Slow and organ-like", "Reaches the audio range",
          "Never self-oscillates" },
    };
    return texts[static_cast<size_t>(style)];
}

const OscStyleData& oscStyle(int style)
{
    static constexpr OscStyleData data[numStyles] = {
        { 1.5, 1.0, 0.4, 0.992, {}, 1, true },
        { 0.0, 0.0, 0.0, 0.95, {}, 1.74, true },
        { 3.0, 2.5, 1.0, 0.99 },
        { 5.0, 3.0, 1.0, 0.99, { 1.0f, 0.77f, 1.0f, 1.0f } },
        { 0.7, 0.5, 0.2, 0.98, { 1.0f, 0.52f, 1.58f, 1.0f } },
        { 6.0, 3.0, 0.8, 0.90 },
        { 4.0, 5.0, 1.5, 1.00 },
        { 2.5, 2.0, 0.6, 1.00, {}, 1, true },
        { 3.0, 2.0, 0.0, 0.95 },
    };
    return data[static_cast<size_t>(style)];
}

double lowRangeSemitones(int style)
{
    switch (static_cast<Style>(style))
    {
        case Style::P5: return 90; // -7.5 V at 1 V per octave
        case Style::MM: return 60; // a second capacitor, about 32 times lower
        default: return 84;        // Jupiter-8
    }
}

double crossModOctaves(int style, double amount)
{
    // The knob has a quadratic law, so the root is its position: 3 octaves at the centre of the Jupiter-8's.
    return static_cast<Style>(style) == Style::J8 ? 6.0 * std::sqrt(amount) : 4.0 * amount;
}

const FilterStyleData& filterStyle(int style)
{
    static constexpr double none = 1.0e9;
    static constexpr FilterStyleData data[numStyles] = {
        { 2.80, 1.55, 3.60, 1.0, 3.95, 0.13, 0.281, 0.260 }, // J8
        { 3.00, 1.60, 4.35, 1.5, none, 0.31, 0.281, 0.260 }, // J6
        { 6.00, 0.55, 5.70, 1.0, none, 0.00, 0.0110, 0.0, 0.03, -0.03, 3.0 }, // P5
        { 6.00, 0.76, 4.30, 1.0, none, 0.00, 0.0188, 0.0, 0.03, -0.03, 3.0 }, // OB (Core A)
        { 1.50, 1.50, 4.06, 1.0, none, 0.15, 0.851, 2.490 }, // M12
        { 3.00, 1.00, 0.00, 1.0, none, 0.00, 0.000, 0.000 }, // CS
        { 2.00, 3.70, 5.00, 1.0, none, 0.00, 0.062, 0.512, 0.0, 0.0, 0.0, 1.35, 0.41, 0.63 }, // MM
        { 1.10, 0.90, 5.40, 1.2, none, 0.10, 0.489, 0.585, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.34, true }, // P6
        { 0.60, 1.00, 1.85, 1.0, 1.95, 0.00, 0.000, 0.000 }, // PS
    };
    return data[static_cast<size_t>(style)];
}

ResolvedFilter resolveFilter(int style, int mode)
{
    const auto st = static_cast<Style>(style);
    if (st == Style::PS)
        return { FilterCore::SallenKey, ModeLP2, mode != ModeLP2 };

    if (st == Style::CS)
    {
        switch (mode)
        {
            case ModeLP2:
            case ModeHP2:
            case ModeBP2:
            case ModeNotch: return { FilterCore::Svf, mode, false };
            case ModeHP1:
            case ModeHP3: return { FilterCore::Svf, ModeHP2, true };
            case ModeBP4:
            case ModeHP2LP1:
            case ModeHP3LP1: return { FilterCore::Svf, ModeBP2, true };
            case ModePhase:
            case ModeNotchLP1: return { FilterCore::Svf, ModeNotch, true };
            default: return { FilterCore::Svf, ModeLP2, true };
        }
    }

    if (st == Style::OB && (mode == ModeLP2 || mode == ModeHP2 || mode == ModeBP2 || mode == ModeNotch))
        return { FilterCore::Svf, mode, false };

    // Matrix-12: switch S1 takes the first section out in these modes.
    const bool threeSections = st == Style::M12
                               && (mode == ModeLP1 || mode == ModeLP3 || mode == ModeHP1 || mode == ModeHP2
                                   || mode == ModeHP3 || mode == ModeNotch || mode == ModePhase);
    return { st == Style::MM ? FilterCore::Ladder : FilterCore::Ota, mode, false, threeSections };
}

FilterModes filterModes(int style)
{
    const auto isOriginal = [st = static_cast<Style>(style)](int mode)
    {
        switch (st)
        {
            case Style::M12: return true;
            case Style::J8:
            case Style::OB: return mode == ModeLP2 || mode == ModeLP4;
            case Style::CS:
            case Style::PS: return mode == ModeLP2;
            default: return mode == ModeLP4;
        }
    };
    FilterModes modes;
    for (int mode = 0; mode < numFilterModes; ++mode)
        if (!resolveFilter(style, mode).fallback)
            (isOriginal(mode) ? modes.original : modes.extended).push_back(mode);
    return modes;
}

double filterResonance(int style, FilterCore core, double r)
{
    if (core == FilterCore::Svf)
    {
        // OB: 24^r with a rise at the top, up to Q = 48, just below self-oscillation.
        if (static_cast<Style>(style) == Style::OB)
            return 0.5 * std::pow(24.0, r) * std::exp2(2.0 * std::pow(r, 6.0));
        return 0.5 * std::pow(10.0, r);
    }
    const auto& d = filterStyle(style);
    return d.kMax * (d.kPow == 1.0 ? r : std::pow(r, d.kPow));
}

double filterTune(int style, const ResolvedFilter& filter, double k)
{
    const bool oscillates =
        (filter.core == FilterCore::Ota || filter.core == FilterCore::Ladder) && !filter.threeSections;
    if (!oscillates || k <= 4.0)
        return 1.0;
    const auto& d = filterStyle(style);
    const double delta = k - 4.0;
    return 1.0 + d.tuneA * delta / (1.0 + d.tuneB * delta);
}

const std::array<double, 5>& modeWeights(int style, int mode)
{
    if (static_cast<Style>(style) == Style::M12 && mode == ModePhase)
        return matrixPhase;
    if (static_cast<Style>(style) == Style::M12 && mode == ModePhaseLP1)
        return matrixPhaseLP1;
    return weights[static_cast<size_t>(mode)];
}

double filterMagnitude(int style, int mode, double fc, double r, double f)
{
    using C = std::complex<double>;
    const auto filter = resolveFilter(style, mode);
    const double q = filterResonance(style, filter.core, r);
    const C s(0.0, f / fc);

    if (filter.core == FilterCore::SallenKey)
        return std::abs(1.0 / (s * s + (2.0 - q) * s + 1.0));

    if (filter.core == FilterCore::Svf)
    {
        const C den = s * s + s / q + 1.0;
        switch (filter.mode)
        {
            case ModeHP2: return std::abs(s * s / den);
            case ModeBP2: return std::abs(s / std::min(q, bandpassQ) / den);
            case ModeNotch: return std::abs((s * s + 1.0) / den);
            default: return std::abs(1.0 / den);
        }
    }

    const C x = 1.0 / (1.0 + s);
    const auto& a = modeWeights(style, filter.mode);
    const C x2 = x * x;
    const C sum = a[0] + a[1] * x + a[2] * x2 + a[3] * x2 * x + a[4] * x2 * x2;
    const C loop = filter.threeSections ? x2 * x : x2 * x2;
    return std::abs((1.0 + filterStyle(style).c * q) * sum / (1.0 + q * loop));
}

double highpassMagnitude(bool slope12, double fh, double r, double f)
{
    using C = std::complex<double>;
    const C s(0.0, f / fh);
    return slope12 ? std::abs(s * s / (s * s + s / highpassQ(r) + 1.0)) : std::abs(s / (1.0 + s));
}

double j6HighpassCutoff(int step)
{
    // Juno-60 chorus board, service notes p. 11: a switch (IC5) puts C29, C28 or C27 or none in front of R66 to
    // ground and R69 into the amplifier. The two coupling capacitors of 10 uF reach down to 1 Hz.
    constexpr double farads[numJ6HighpassSteps] = { 0, 22.0e-9, 10.0e-9, 4.7e-9 };
    constexpr double ohms = 470.0e3 * 33.0e3 / (470.0e3 + 33.0e3);
    return step > 0 ? 1.0 / (2.0 * pi * ohms * farads[step]) : 0.0;
}

double envAttackTime(int style, double x) { return attackLaws[style].at(unit(x)); }
double envDecayTime(int style, double x) { return decayLaws[style].at(unit(x)); }
double envAttackLimit(int style) { return limitOf(attackLaws[style]); }
double envDecayLimit(int style) { return limitOf(decayLaws[style]); }
double envAttackPosition(int style, double seconds) { return attackLaws[style].pos(seconds); }
double envDecayPosition(int style, double seconds) { return decayLaws[style].pos(seconds); }

double envAttackTarget(int style)
{
    static constexpr double targets[numStyles] = { 1.5, 1.5, 1.3, 1.3, 0.0, 1.2, 1.3, 1.3, 1.1 };
    return targets[style];
}

double lfoRateHz(int style, double x) { return expLaw(rateLaws[style].a, rateLaws[style].b, unit(x)); }
double lfoRatePosition(int style, double hz) { return unit(expPos(rateLaws[style].a, rateLaws[style].b, hz)); }
double lfoDelaySeconds(int style, double x) { return lfoDelayMax[style] * unit(x) * unit(x); }
double lfoDelayPosition(int style, double s) { return unit(std::sqrt(std::max(0.0, s) / lfoDelayMax[style])); }
bool lfoDelayIsSilence(int style) { return lfoDelayLaws[style].silent >= 1.0; }

double lfoDelayGain(int style, double delaySeconds, double t)
{
    if (delaySeconds <= 0 || t < 0)
        return 1.0;
    const auto& law = lfoDelayLaws[style];
    const double fade = std::min(law.fade, law.longestFade / delaySeconds);
    return std::clamp((t / delaySeconds - law.silent) / fade, 0.0, 1.0);
}

double lfoPeak(int style, int wave)
{
    const bool isSawOrSquare = wave >= 2 && wave <= 4;
    return isSawOrSquare ? lfoPeaks[style] : 0.0;
}

double lfoShape(int wave, double phase, double peak)
{
    if (peak > 0)
        return 0.5 * peak * (1.0 + lfoShape(wave, phase));
    switch (wave)
    {
        case 0: return phase < 0.25 ? 4 * phase : (phase < 0.75 ? 2 - 4 * phase : 4 * phase - 4);
        case 1: return std::sin(2 * pi * phase);
        case 2: return 2 * phase - 1;
        case 3: return 1 - 2 * phase;
        case 4: return phase < 0.5 ? 1.0 : -1.0;
        default: return 0;
    }
}

namespace
{
/** Distance from `phase` to the event at `at` in control steps, below 0 before it. */
double stepsFrom(double at, double phase, double step)
{
    const double d = phase - at;
    return (d - std::round(d)) / step;
}
/** What a jump of height 1 needs when it is spread with a triangle of one control step on each side. */
double jumpRest(double steps)
{
    const double left = std::max(0.0, 1.0 - std::abs(steps));
    return (steps < 0 ? 0.5 : -0.5) * left * left;
}
/** The same for a corner that changes the slope by 1 per control step. */
double cornerRest(double steps)
{
    const double left = std::max(0.0, 1.0 - std::abs(steps));
    return left * left * left / 6.0;
}
} // namespace

double lfoShapeSmoothed(int wave, double phase, double step, double peak)
{
    const double s = lfoShape(wave, phase, peak);
    if (step <= 0)
        return s;
    const auto jump = [&](double at) { return jumpRest(stepsFrom(at, phase, step)); };
    const auto corner = [&](double at) { return cornerRest(stepsFrom(at, phase, step)); };
    const double height = peak > 0 ? peak : 2.0;
    switch (wave)
    {
        case 0: return s + 4 * height * step * (corner(0.75) - corner(0.25));
        case 2: return s - height * jump(0);
        case 3: return s + height * jump(0);
        case 4: return s + height * (jump(0) - jump(0.5));
        default: return s;
    }
}

namespace
{
/** Rate laws a*(b/a)^speed of the slot effects; the J6 laws "c * 4^(s - 0.5)" in that form. */
constexpr double fxLow[numFxTypes] = { 1, 0.513 / 2, 0.863 / 2, 9.5 / 2, 0.2, 0.1, 0.028, 0.1, 0.75 };
constexpr double fxHigh[numFxTypes] = { 1, 0.513 * 2, 0.863 * 2, 9.5 * 2, 8, 10, 1.2, 2, 1 / 0.056 };
} // namespace

double fxRateHz(int type, double speed)
{
    return type == FxOff ? 0.0 : expLaw(fxLow[type], fxHigh[type], unit(speed));
}
double fxRatePosition(int type, double hz)
{
    return type == FxOff ? 0.5 : unit(expPos(fxLow[type], fxHigh[type], hz));
}

StyleEffects styleEffects(int style)
{
    switch (static_cast<Style>(style))
    {
        case Style::J6: return { false, false, FxJ6Chorus1, FxOff, false };
        case Style::P6: return { false, false, FxP6Ensemble, FxOff, false };
        case Style::CS: return { false, false, FxCsChorus, FxOff, false };
        case Style::PS: return { false, true, FxOff, FxOff, false };
        default: return { false, false, FxOff, FxOff, false };
    }
}

double delaySeconds(bool sync, double freeMs, int note, int feel, double bpm)
{
    double t = freeMs * 0.001;
    if (sync)
    {
        static constexpr double quarters[3] = { 1.0, 0.5, 0.25 };
        static constexpr double factors[3] = { 1.0, 2.0 / 3.0, 1.5 };
        t = 60.0 / std::max(1.0e-3, bpm) * quarters[note] * factors[feel];
    }
    return std::clamp(t, 0.001, 3.0);
}

} // namespace polysub
