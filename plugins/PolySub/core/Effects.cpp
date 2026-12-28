#include "Effects.h"

#include "MathUtil.h"
#include "Simd.h"

#include <cstring>

namespace polysub
{

namespace
{
constexpr double pi = std::numbers::pi;

double triangle(double phase) { return lfoShape(0, phase); }
double sine(double phase) { return std::sin(2.0 * pi * phase); }
double advancePhase(double phase, double amount)
{
    phase += amount;
    return phase - std::floor(phase);
}

/** Moves a 0..1 fade by one control step towards its target. */
double moveFade(double fade, bool on, double seconds, double dt)
{
    return std::clamp(fade + (on ? dt : -dt) / seconds, 0.0, 1.0);
}
constexpr double switchFade = 0.005;
constexpr double stepFade = 0.02; // Juno high-pass, long enough for loud basses
constexpr float silence = 1.0e-6f; // -120 dBFS

/** P6 Ensemble: rate of the fast LFO against the slow one. Each is a ring of three inverters, every stage a
    low-pass of the R and C in its feedback: 10 MOhm with 0.15 uF and 3.3 MOhm with 0.022 uF (KLM-368: R206-208,
    C88-90; R200/202/204, C85-87). They swing where a stage turns by 60 degrees: sqrt(3)/(2*pi*R*C). */
constexpr double ensembleRatio = (10.0e6 * 0.15e-6) / (3.3e6 * 0.022e-6);
/** Its depth in ms against the 1.5 ms of the slow one: they reach the clock through 1.2 MOhm (R221-223) and
    100 kOhm (R218-220). */
constexpr double ensembleFastDepth = 1.5 * 100.0e3 / 1.2e6;
/** Level of the three lines without the dry signal, as loud as with it in 1.1.0 (D). */
constexpr float ensembleGain = 1.14f;
/** P6 Chorus: level of the delayed signal against the dry one (service manual, fig. 8; KLM-368: R91, R100) */
constexpr float chorusWet = 0.5f;

// CS Chorus and CS Tremolo: boards OE1 and OE2 of the CS-80 (service manual pp. 55-58), later revision.
/** The fast LFO A against the slow one B: 56 ms and 0.5 s at full speed (adjustment procedures p. 21). */
constexpr double csRatio = 0.5 / 0.056;
/** Delay of the first tap in ms: 256 clock periods of 9.75 us, the middle of the 7 to 12.5 us of p. 21. The
    second one is twice as long. */
constexpr double csDelay = 2.5;
/** How far the LFOs move the gains at full depth, and the delays against the gains (D). */
constexpr double csChorusSwing = 0.7, csTremoloSwing = 0.54, csClockShare = 1.0 / 7.0;
/** The first tap against the dry signal: 1.4 times as loud at 1 kHz, where the filters pass most, 0.215 (D). The
    second one is set lower by 0.58 : 0.65 V (p. 21). */
constexpr double csFirstTap = 1.4 / 0.215, csSecondTap = csFirstTap * 0.58 / 0.65;
/** They keep the loudness of 1.1.0 (D). */
constexpr double csChorusLevel = 0.8, csTremoloLevel = 0.37;
} // namespace

// ---- Low-pass ---------------------------------------------------------------------------------------------

void LowPass::Coefficients::setBilinear(double cutoff, double sampleRate)
{
    const double gd = std::tan(pi * std::min(cutoff, 0.45 * sampleRate) / sampleRate);
    const double r = std::numbers::sqrt2;
    g = static_cast<float>(gd);
    a = static_cast<float>(r + gd);
    h = static_cast<float>(1.0 / (1.0 + gd * (r + gd)));
    band = high = 0;
}

void LowPass::Coefficients::setMatched(double cutoff, double q, double sampleRate)
{
    // The poles z² + a1·z + a2 are those of the analog filter, moved with z = exp(s/fs).
    const double w = 2.0 * pi * cutoff / sampleRate;
    double a1 = -std::exp(-w), a2 = 0;
    if (q > 0)
    {
        const double damp = 0.5 / q, turn = w * std::sqrt(std::abs(1.0 - damp * damp));
        a1 = -2.0 * std::exp(-w * damp) * (damp < 1.0 ? std::cos(turn) : std::cosh(turn));
        a2 = std::exp(-2.0 * w * damp);
    }
    const double nyquist = 1.0 - a1 + a2;
    const double g2 = (1.0 + a1 + a2) / nyquist, kg = 2.0 * (1.0 - a2) / nyquist;
    const double gd = std::sqrt(g2), k = kg / gd;
    g = static_cast<float>(gd);
    a = static_cast<float>(k + gd);
    h = static_cast<float>(1.0 / (1.0 + gd * (k + gd)));

    // The zeros give the analog gain at half the sample rate and halfway there (in octaves) from the
    // cutoff; at 0 Hz it is 1 anyway.
    const auto analogPower = [&](double f)
    {
        const double r2 = (f / cutoff) * (f / cutoff);
        return q > 0 ? 1.0 / ((1.0 - r2) * (1.0 - r2) + r2 / (q * q)) : 1.0 / (1.0 + r2);
    };
    const double top = std::sqrt(analogPower(0.5 * sampleRate));
    const double at = std::min(std::sqrt(cutoff * 0.5 * sampleRate), 0.45 * sampleRate);
    const double u = std::tan(pi * at / sampleRate), u2 = u * u;
    const double poles = (g2 - u2) * (g2 - u2) + kg * kg * u2;
    const double rest = analogPower(at) * poles - (g2 - top * u2) * (g2 - top * u2);
    high = static_cast<float>(top);
    band = static_cast<float>(std::sqrt(std::max(0.0, rest / (u2 * g2))));
}

void LowPass::Coefficients::setHighPass(double cutoff, double q, double sampleRate)
{
    const double gd = std::tan(pi * std::min(cutoff, 0.45 * sampleRate) / sampleRate), k = 1.0 / q;
    g = static_cast<float>(gd);
    a = static_cast<float>(k + gd);
    h = static_cast<float>(1.0 / (1.0 + gd * (k + gd)));
    low = band = 0;
    high = 1;
}

// ---- Filters of the slot effects ----------------------------------------------------------------------------

namespace
{
enum class SectionKind
{
    Matched,
    Bilinear,
    HighPass
};

/** One section as it stands in the schematic. */
struct Section
{
    double cutoff = 0; ///< Hz; 0: no section
    double q = 0;      ///< 0: one pole
    SectionKind kind = SectionKind::Matched;
};

Section onePole(double ohms, double farads)
{
    return { 1.0 / (2.0 * pi * ohms * farads) };
}

/** Two equal resistors and a follower: the capacitor from its output, and the one to ground. */
Section sallenKey(double ohms, double feedback, double ground)
{
    return { 1.0 / (2.0 * pi * ohms * std::sqrt(feedback * ground)), 0.5 * std::sqrt(feedback / ground) };
}

/** Two RC high-passes in series. */
Section highPasses(double ohms1, double farads1, double ohms2, double farads2)
{
    const double a = 1.0 / (ohms1 * farads1), b = 1.0 / (ohms2 * farads2);
    return { std::sqrt(a * b) / (2.0 * pi), std::sqrt(a * b) / (a + b), SectionKind::HighPass };
}
double parallel(double a, double b) { return a * b / (a + b); }

struct SlotFilters
{
    Section before[FilterChain::most], after[FilterChain::most];
};

/** What stands in front of and behind the delay lines of each effect (R-E18), up to three sections each. */
SlotFilters slotFilters(int type)
{
    switch (type)
    {
        case FxJ6Chorus1:
        case FxJ6Chorus2:
        case FxJ6Chorus12:
        {
            // Juno-60 chorus board, service notes p. 11.
            const Section first = sallenKey(22.0e3, 820.0e-12, 680.0e-12); // R83/84, C39/38 and R22/21, C9/8
            const Section second = sallenKey(22.0e3, 1.8e-9, 270.0e-12); // R81/80, C37/36 and R24/26, C11/13
            const Section input = onePole(10.0e3, 2.2e-9);               // R15, C7
            return { { first, second, input }, { first, second } };
        }
        case FxCsChorus:
        case FxCsTremolo:
        {
            // CS-80, later revision. OE2: the same low-pass in front of the delay chip and behind each half of it,
            // the coupling into the amplifier behind that, and the load of each VCA, which the 100 kOhm of the mixer
            // on OE1 share. OE1: the coupling behind that mixer into the switch, 68 kOhm and the output amplifier.
            const Section low = sallenKey(10.0e3, 1.8e-9, 680.0e-12);
            const double load = parallel(10.0e3, 68.0e3 + parallel(10.0e3, 100.0e3));
            return { { low, highPasses(10.0e3, 0.1e-6, load, 0.01e-6) },
                     { low, onePole(parallel(27.0e3, 100.0e3), 0.015e-6) } };
        }
        default:
            return { {}, { { 9000.0, 1.0 / std::numbers::sqrt2, SectionKind::Bilinear } } }; // D
    }
}

FilterChain makeChain(const Section (&sections)[FilterChain::most], double sampleRate)
{
    FilterChain chain;
    for (const auto& s : sections)
    {
        if (s.cutoff <= 0)
            continue;
        auto& c = chain.sections[chain.count++];
        switch (s.kind)
        {
            case SectionKind::Matched: c.setMatched(s.cutoff, s.q, sampleRate); break;
            case SectionKind::Bilinear: c.setBilinear(s.cutoff, sampleRate); break;
            case SectionKind::HighPass: c.setHighPass(s.cutoff, s.q, sampleRate); break;
        }
    }
    return chain;
}
} // namespace

// ---- Juno high-pass -------------------------------------------------------------------------------------------

void J6Highpass::prepare(double sampleRate)
{
    fs = sampleRate;
    for (int step = 1; step < numJ6HighpassSteps; ++step)
    {
        const double g = std::tan(pi * j6HighpassCutoff(step) / fs);
        gains[step] = static_cast<float>(g / (1.0 + g));
    }
    reset();
}

void J6Highpass::reset()
{
    state[0] = state[1] = 0;
    fade = 0;
}

void J6Highpass::settle(int step)
{
    fade = step > 0 ? 1.0 : 0.0;
    gain = gains[step];
}

bool J6Highpass::hasTail() const { return std::max(std::abs(state[0]), std::abs(state[1])) > silence; }

void J6Highpass::process(float* audio, int n, int step)
{
    const double dt = n / fs;
    // Between two steps the cutoff glides; from and to step 0 the part below it fades out and in.
    float from = gain;
    if (step > 0)
    {
        const auto most = static_cast<float>((gains[numJ6HighpassSteps - 1] - gains[1]) * dt / stepFade);
        gain = fade > 0 ? gain + std::clamp(gains[step] - gain, -most, most) : gains[step];
        from = fade > 0 ? from : gain;
    }
    const auto smooth = [](double x) { return static_cast<float>(x * x * (3.0 - 2.0 * x)); };
    float share = smooth(fade);
    fade = moveFade(fade, step > 0, stepFade, dt);
    const float shareStep = (smooth(fade) - share) / static_cast<float>(n);
    const float gainStep = (gain - from) / static_cast<float>(n);

    for (int i = 0; i < n; ++i)
    {
        share += shareStep;
        from += gainStep;
        for (int ch = 0; ch < 2; ++ch)
        {
            float& x = audio[2 * i + ch];
            const float move = (x - state[ch]) * from, low = state[ch] + move;
            state[ch] = low + move;
            x -= share * low;
        }
    }
    if (fade <= 0)
        reset();
}

// ---- Effect slot --------------------------------------------------------------------------------------------

void EffectSlot::prepare(double sampleRate)
{
    fs = sampleRate;
    line.assign(length, 0.0f);
    for (int type = 0; type < numFxTypes; ++type)
    {
        const SlotFilters f = slotFilters(type);
        filters[type] = { makeChain(f.before, fs), makeChain(f.after, fs) };
    }
    active = FxOff;
    reset();
}

void EffectSlot::reset()
{
    std::fill(line.begin(), line.end(), 0.0f);
    writeAt = 0;
    std::fill(std::begin(beforeLine), std::end(beforeLine), LowPass {});
    for (auto& states : afterTap)
        std::fill(std::begin(states), std::end(states), LowPass {});
    phase = secondPhase = 0;
    fade = 0;
    primed = false;
    mixRamp = {};
    for (auto& gain : tapGains)
        gain = {};
    dryMonoRamp = {};
    wetMonoRamp = {};
}

float EffectSlot::read(float delaySamples) const
{
    // Four-point Hermite interpolation; the shortest delay of all effects is above two samples.
    const float position = static_cast<float>(writeAt + length) - delaySamples;
    const auto whole = static_cast<int>(position);
    const float t = position - static_cast<float>(whole);
    const auto at = [&](int i) { return line[static_cast<size_t>((whole + i) & (length - 1))]; };
    const float a = at(-1), b = at(0), c = at(1), d = at(2);
    const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * d, c3 = 0.5f * (d - a) + 1.5f * (b - c);
    return b + t * (c1 + t * (c2 + t * c3));
}

float EffectSlot::readFine(float delaySamples) const
{
    // Six-point Lagrange interpolation, for an output that has no dry signal beside its lines.
    const float position = static_cast<float>(writeAt + length) - delaySamples;
    const auto whole = static_cast<int>(position);
    const float t = position - static_cast<float>(whole);
    const auto at = [&](int i) { return line[static_cast<size_t>((whole + i) & (length - 1))]; };
    const float a = t + 2, b = t + 1, d = t - 1, e = t - 2, f = t - 3;
    const float ab = a * b, de = d * e, abt = ab * t, def = de * f;
    return t * def * (b * at(-2) * (-1.0f / 120) + a * at(-1) * (1.0f / 24)) - ab * def * at(0) * (1.0f / 12)
           + abt * (e * f * at(1) * (1.0f / 12) - d * f * at(2) * (1.0f / 24) + de * at(3) * (1.0f / 120));
}

void EffectSlot::process(float* audio, int n, int type, double speed, double depth, double mix,
                         bool moveTogether, bool toMono)
{
    const double dt = n / fs;
    if (type != active && type != FxOff)
    {
        reset();
        active = type;
    }
    const bool on = type != FxOff;
    if (!on && active == FxOff)
        return;

    fade = moveFade(fade, on, on ? 0.02 : switchFade, dt);

    // Changed while it sounds, the output crossfades.
    monoShare = primed ? moveFade(monoShare, toMono, 0.05, dt) : (toMono ? 1.0 : 0.0);

    // ---- Modulation at the end of this control step ----
    const double rate = fxRateHz(active, speed);
    currentRate = rate;
    phase = advancePhase(phase, rate * dt);
    const bool cs = active == FxCsChorus || active == FxCsTremolo;
    secondPhase = advancePhase(secondPhase, rate * (cs ? 1.0 / csRatio : ensembleRatio) * dt);
    const double tri = triangle(phase), sin = sine(phase);
    double ms[3] {};
    int taps = 2;
    double gains[4] { 1, 1, 1, 1 }; // CS: taps 1 and 2 on the left, 1 and 2 on the right
    switch (active)
    {
        case FxJ6Chorus1:
        case FxJ6Chorus2:
            ms[0] = std::max(0.5, 3.3 + 3.8 * depth * tri);
            ms[1] = std::max(0.5, 3.3 - 3.8 * depth * tri);
            break;
        case FxJ6Chorus12:
        {
            // Changed while it sounds, the right line glides to its new course instead of jumping.
            together = primed ? moveFade(together, moveTogether, 0.05, dt) : (moveTogether ? 1.0 : 0.0);
            const double swing = 0.4 * depth * sin;
            ms[0] = 3.3 + swing;
            ms[1] = 3.3 + (2.0 * together - 1.0) * swing;
            break;
        }
        case FxP6Chorus:
            ms[0] = 3.8 + 1.8 * depth * tri;
            taps = 1;
            break;
        case FxP6Phase:
            ms[0] = std::max(0.2, 1.0 + 1.6 * depth * tri);
            taps = 1;
            break;
        case FxP6Ensemble:
            for (int i = 0; i < 3; ++i)
                ms[i] = 5.0
                        + 2.0 * depth
                              * (1.5 * sine(advancePhase(phase, i / 3.0))
                                 + ensembleFastDepth * sine(advancePhase(secondPhase, i / 3.0)));
            taps = 3;
            break;
        case FxCsChorus:
        case FxCsTremolo:
        {
            const double swing = depth * (active == FxCsChorus ? csChorusSwing : csTremoloSwing);
            const double level = active == FxCsChorus ? csChorusLevel : csTremoloLevel;
            const double a = swing * sin, b = swing * sine(secondPhase);
            // Both LFOs reach the clock, A inverted.
            ms[0] = csDelay * (1.0 + csClockShare * (b - a));
            ms[1] = 2.0 * ms[0];
            gains[0] = level * csFirstTap * (1.0 + a);
            gains[1] = level * csSecondTap * (1.0 + b);
            gains[2] = level * csFirstTap * (1.0 - b);
            gains[3] = level * csSecondTap * (1.0 - a);
            break;
        }
        default: break;
    }

    float delays[3] {}, steps[3] {};
    for (int i = 0; i < taps; ++i)
    {
        currentDelayMs[i] = ms[i];
        const auto target = static_cast<float>(ms[i] * 0.001 * fs);
        delays[i] = primed ? delayFrom[i] : target;
        steps[i] = (target - delays[i]) / static_cast<float>(n);
        delayFrom[i] = target;
    }
    primed = true;

    auto wetShare = mixRamp.to(mix * fade, n);
    StepRamp::Line tapGain[4] { tapGains[0].to(gains[0], n), tapGains[1].to(gains[1], n), tapGains[2].to(gains[2], n),
                                tapGains[3].to(gains[3], n) };
    const auto csDry = static_cast<float>(active == FxCsChorus ? csChorusLevel : csTremoloLevel);
    const bool isP6 = active == FxP6Chorus || active == FxP6Phase || active == FxP6Ensemble;
    const double share = monoShare * monoShare * (3.0 - 2.0 * monoShare); // without corners
    auto dryMono = dryMonoRamp.to(share * fade, n), wetMono = wetMonoRamp.to(share, n);
    const auto blend = [](float a, float b, float part) { return (1.0f - part) * a + part * b; };
    // Filtering in front of the line also keeps the interpolation from aliasing.
    const auto& [before, after] = filters[active];

    for (int i = 0; i < n; ++i)
    {
        float xl = audio[2 * i], xr = audio[2 * i + 1];
        const float mono = 0.5f * (xl + xr);
        line[static_cast<size_t>(writeAt)] = before.process(mono, beforeLine);

        float w[3] {};
        for (int k = 0; k < taps; ++k)
        {
            delays[k] += steps[k];
            const float tap = active == FxP6Ensemble ? readFine(delays[k]) : read(delays[k]);
            w[k] = after.process(tap, afterTap[k]);
        }
        writeAt = (writeAt + 1) & (length - 1);

        float yl = xl, yr = xr, both = 0; // both: what the P6 effects give on either side in mono
        switch (active)
        {
            case FxP6Chorus:
                yl += chorusWet * w[0];
                yr -= chorusWet * w[0];
                both = mono + chorusWet * w[0];
                break;
            case FxP6Phase:
                yl += w[0];
                yr += w[0];
                both = mono + w[0];
                break;
            case FxP6Ensemble:
                // No dry signal. The three lines have equal parts in (yl + yr) / 2, as in the mono original.
                yl = ensembleGain * (w[0] + 0.5f * w[1]);
                yr = ensembleGain * (w[2] + 0.5f * w[1]);
                both = 0.5f * ensembleGain * (w[0] + w[1] + w[2]);
                break;
            case FxCsChorus:
            case FxCsTremolo:
                // The two taps change places between the sides.
                yl = csDry * xl + tapGain[0].next() * w[0] + tapGain[1].next() * w[1];
                yr = csDry * xr + tapGain[2].next() * w[0] + tapGain[3].next() * w[1];
                break;
            default:
                yl += 1.12f * w[0];
                yr += 1.12f * w[1];
                break;
        }
        if (isP6)
        {
            const float dry = dryMono.next(), wet = wetMono.next();
            xl = blend(xl, mono, dry);
            xr = blend(xr, mono, dry);
            yl = blend(yl, both, wet);
            yr = blend(yr, both, wet);
        }
        const float effect = wetShare.next();
        audio[2 * i] = blend(xl, yl, effect);
        audio[2 * i + 1] = blend(xr, yr, effect);
    }

    if (!on && fade <= 0)
    {
        active = FxOff;
        reset();
    }
}

// ---- Delay ----------------------------------------------------------------------------------------------------

void StereoDelay::prepare(double sampleRate)
{
    fs = sampleRate;
    size = static_cast<int>(std::ceil(3.0 * fs)) + 256;
    line.assign(static_cast<size_t>(2 * size), 0.0f);
    crossfadeLength = std::max(1, static_cast<int>(std::lround(0.05 * fs)));
    reset();
}

void StereoDelay::reset()
{
    writeAt = 0;
    written = 0;
    current = next = 0;
    crossfade = 0;
    low[0] = low[1] = 0;
    gain = 0;
    tapPeak = 0;
    mixRamp = {};
    feedbackRamp = {};
}

float StereoDelay::read(int channel, int delay) const
{
    if (delay > written)
        return 0;
    int at = writeAt - delay;
    if (at < 0)
        at += size;
    return line[static_cast<size_t>(2 * at + channel)];
}

void StereoDelay::process(float* audio, int n, bool on, double seconds, double feedback, double decay, double mix)
{
    const int wanted = std::clamp(static_cast<int>(std::lround(seconds * fs)), 1, size - 2);
    if (current == 0)
        current = next = wanted;
    if (crossfade == 0 && wanted != current)
    {
        next = wanted;
        crossfade = crossfadeLength;
    }

    const double cutoff = 20000.0 * std::pow(500.0 / 20000.0, decay);
    const auto a = static_cast<float>(1.0 - std::exp(-2.0 * pi * cutoff / fs));
    auto wet = mixRamp.to(mix, n);
    auto loop = feedbackRamp.to(feedback, n);
    const float gainStep = static_cast<float>(1.0 / (switchFade * fs)) * (on ? 1.0f : -1.0f);
    tapPeak = 0;

    for (int i = 0; i < n; ++i)
    {
        float tap[2];
        if (crossfade > 0)
        {
            const float part = static_cast<float>(crossfade) / static_cast<float>(crossfadeLength);
            for (int ch = 0; ch < 2; ++ch)
                tap[ch] = part * read(ch, current) + (1.0f - part) * read(ch, next);
            if (--crossfade == 0)
                current = next;
        }
        else
        {
            tap[0] = read(0, current);
            tap[1] = read(1, current);
        }

        // A delay that has just been switched on has nothing to repeat yet, so only the end is faded.
        gain = on ? 1.0f : std::max(0.0f, gain + gainStep);
        const float share = wet.next() * gain, fb = loop.next();
        for (int ch = 0; ch < 2; ++ch)
        {
            low[ch] += a * (tap[ch] - low[ch]);
            line[static_cast<size_t>(2 * writeAt + ch)] = audio[2 * i + ch] + fb * low[ch];
            audio[2 * i + ch] += share * tap[ch];
            tapPeak = std::max(tapPeak, std::abs(tap[ch]));
        }
        if (++writeAt == size)
            writeAt = 0;
        written = std::min(written + 1, size);
    }
    if (!on && gain <= 0)
        reset();
}

// ---- Chain -------------------------------------------------------------------------------------------------------

namespace
{
// Resonator board of the PS-3300 (R-E18). The high-pass is a unity-gain Sallen-Key stage: two capacitors of
// 33 nF, 150 kOhm from the output to the point between them, 68 kOhm to ground.
constexpr double highCapacitor = 33e-9, highFeedback = 150e3, highGround = 68e3;
// Each band-pass is fed through a divider (1 kOhm, 27 Ohm) and has the gain C105 / (2 C108) = 50 at its peak.
constexpr float resonatorGain = 50.0f * 27.0f / 1027.0f;
} // namespace

void LayerEffects::prepare(double sampleRate)
{
    fs = sampleRate;
    setSourceRate(fs);
    for (auto& s : slots)
        s.prepare(fs);
    delay.prepare(fs);
    ringPhase = 0;
    resPhase = 0;
    ringEnvelope = 0;
    ringStage = 0;
    ringFade = resFade = 0;
    ringLast = 0;
    const double r = std::sqrt(highFeedback * highGround);
    const double g = std::tan(1.0 / (2.0 * r * highCapacitor * fs)), damp = 2.0 * r / highGround;
    highG = static_cast<float>(g);
    highDamp = static_cast<float>(damp);
    highH = static_cast<float>(1.0 / (1.0 + g * (damp + g)));
    reset();
}

void LayerEffects::setSourceRate(double rate)
{
    sourceRate = rate;
    highpass.prepare(rate);
}

void LayerEffects::reset()
{
    highpass.reset();
    for (auto& s : slots)
        s.reset();
    delay.reset();
    clearResonators();
    ringDepthRamp = {};
    resMixRamp = {};
    levelLeft = {};
    levelRight = {};
    quiet = 0;
    idle = true;
}

void LayerEffects::clearResonators()
{
    std::memset(resState, 0, sizeof(resState));
    std::memset(highState, 0, sizeof(highState));
    resPrimed = false;
}

void LayerEffects::processRing(float* audio, int n, const EffectParams& p)
{
    const double dt = n / sourceRate;
    if (ringStage == 1)
    {
        ringEnvelope += dt / p.ringAttack;
        if (ringEnvelope >= 1.0)
        {
            ringEnvelope = 1.0;
            ringStage = 2;
        }
    }
    else if (ringStage == 2)
        ringEnvelope *= fastExp(-5.0 * dt / p.ringDecay);
    ringFrequency = p.ringSpeed * fastExp2(p.ringEnvDepth * ringEnvelope);

    const double fadeFrom = ringFade;
    ringFade = moveFade(ringFade, p.ringOn, switchFade, dt);
    if (fadeFrom <= 0 && ringFade <= 0)
        return;

    auto depth = ringDepthRamp.to(p.ringDepth, n);
    auto fade = static_cast<float>(fadeFrom);
    const auto fadeStep = static_cast<float>((ringFade - fadeFrom) / n);
    const double from = ringLast > 0 ? ringLast : ringFrequency;
    double frequency = from;
    const double frequencyStep = (ringFrequency - from) / n;
    for (int i = 0; i < n; ++i)
    {
        frequency += frequencyStep;
        ringPhase += frequency / sourceRate;
        if (ringPhase >= 1.0)
            ringPhase -= std::floor(ringPhase);
        const float d = depth.next();
        fade += fadeStep;
        const auto s = static_cast<float>(std::sin(2.0 * pi * ringPhase));
        const float factor = 1.0f + fade * d * (s - 1.0f);
        audio[2 * i] *= factor;
        audio[2 * i + 1] *= factor;
    }
    ringLast = ringFrequency;
}

void LayerEffects::processResonators(float* audio, int n, const EffectParams& p)
{
    using simd::F4;
    const double dt = n / fs;
    resPhase = advancePhase(resPhase, p.resRate * dt);
    const double fadeFrom = resFade;
    resFade = moveFade(resFade, p.resOn, switchFade, dt);
    if (fadeFrom <= 0 && resFade <= 0)
    {
        if (resPrimed)
            clearResonators();
        return;
    }

    const double tri = triangle(resPhase);
    float from[4] {}, step[4] {};
    for (int i = 0; i < 3; ++i)
    {
        const double f = p.resF[i] * fastExp2((i == 1 ? -1.0 : 1.0) * p.resDepth * tri);
        resonatorFrequency[i] = f;
        const auto g = static_cast<float>(std::tan(pi * std::min(f, 0.45 * fs) / fs));
        from[i] = resPrimed ? resG[i] : g;
        step[i] = (g - from[i]) / static_cast<float>(n);
        resG[i] = g;
    }
    resPrimed = true;

    F4 g = F4::load(from);
    const F4 gStep = F4::load(step);
    const F4 damp(0.2f), one(1.0f); // Q = 5
    F4 s1[2], s2[2];
    float *h1 = highState[0], *h2 = highState[1];
    for (int ch = 0; ch < 2; ++ch)
    {
        const float a[4] = { resState[0][ch][0], resState[0][ch][1], resState[0][ch][2], 0 };
        const float b[4] = { resState[1][ch][0], resState[1][ch][1], resState[1][ch][2], 0 };
        s1[ch] = F4::load(a);
        s2[ch] = F4::load(b);
    }
    auto mix = resMixRamp.to(p.resMix, n);
    auto fade = static_cast<float>(fadeFrom);
    const auto fadeStep = static_cast<float>((resFade - fadeFrom) / n);
    for (int i = 0; i < n; ++i)
    {
        g += gStep;
        const F4 h = one / (one + g * (damp + g));
        fade += fadeStep;
        const float m = mix.next();
        for (int ch = 0; ch < 2; ++ch)
        {
            const float in = audio[2 * i + ch];
            const float high = (in - (highDamp + highG) * h1[ch] - h2[ch]) * highH;
            const float w1 = highG * high, band = w1 + h1[ch], w2 = highG * band;
            h1[ch] = band + w1;
            h2[ch] += w2 + w2;

            const F4 x(high);
            const F4 hp = (x - (damp + g) * s1[ch] - s2[ch]) * h;
            const F4 v1 = g * hp, bp = v1 + s1[ch];
            s1[ch] = bp + v1;
            const F4 v2 = g * bp;
            s2[ch] = v2 + v2 + s2[ch];
            float lane[4];
            (damp * bp).store(lane);
            // Both sides of the intensity control are taken behind the high-pass.
            const float out = (1.0f - m) * high + resonatorGain * m * (lane[0] + lane[1] + lane[2]);
            audio[2 * i + ch] = in + fade * (out - in);
        }
    }
    for (int ch = 0; ch < 2; ++ch)
    {
        float a[4], b[4];
        s1[ch].store(a);
        s2[ch].store(b);
        for (int k = 0; k < 3; ++k)
        {
            resState[0][ch][k] = a[k];
            resState[1][ch][k] = b[k];
        }
    }
}

void LayerEffects::settle(const EffectParams& p)
{
    highpass.settle(p.j6HighpassStep);
    for (int k = 0; k < 2; ++k)
        slots[k].settle(p.fxType[k]);
    ringFade = p.ringOn ? 1.0 : 0.0;
    resFade = p.resOn ? 1.0 : 0.0;
}

void LayerEffects::processSource(float* audio, int n, const EffectParams& p)
{
    if (idle)
        settle(p);
    if (highpass.isActive(p.j6HighpassStep))
        highpass.process(audio, n, p.j6HighpassStep);
    processRing(audio, n, p);
}

void LayerEffects::process(float* audio, int n, const EffectParams& p, bool inputSilent)
{
    if (idle)
        settle(p);
    if (inputSilent && idle)
        return;
    idle = false;

    processResonators(audio, n, p);
    for (int k = 0; k < 2; ++k)
        if (slots[k].isActive(p.fxType[k]))
            slots[k].process(audio, n, p.fxType[k], p.fxSpeed[k], p.fxDepth[k], p.fxMix[k], p.fxTogether[k],
                             p.fxMono[k]);
    if (delay.isActive(p.dlyOn))
        delay.process(audio, n, p.dlyOn, p.dlySeconds, p.dlyFeedback, p.dlyDecay, p.dlyMix);
    else
        delay.tapPeak = 0;

    auto left = levelLeft.to(p.level * std::min(1.0, 1.0 - p.pan), n);
    auto right = levelRight.to(p.level * std::min(1.0, 1.0 + p.pan), n);
    float peak = 0;
    for (int i = 0; i < n; ++i)
    {
        peak = std::max({ peak, std::abs(audio[2 * i]), std::abs(audio[2 * i + 1]) });
        audio[2 * i] *= left.next();
        audio[2 * i + 1] *= right.next();
    }

    // Idle once nothing above -120 dBFS has come out of any line for as long as the longest line.
    if (inputSilent && peak < silence && delay.tapPeak < silence)
        quiet += n;
    else
        quiet = 0;
    // Both slots together delay by up to 17 ms without a dry signal (two P6 Ensembles).
    const double longest = 0.02 + (delay.isActive(p.dlyOn) ? 0.06 + std::max(p.dlySeconds, delay.delaySamples() / fs) : 0.0);
    if (static_cast<double>(quiet) > longest * fs)
    {
        reset();
        std::memset(audio, 0, sizeof(float) * 2 * static_cast<size_t>(n));
    }
}

} // namespace polysub
