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
constexpr float silence = 1.0e-6f; // -120 dBFS
} // namespace

// ---- Two-pole low-pass ------------------------------------------------------------------------------------

void LowPass2::Coefficients::set(double cutoff, double sampleRate)
{
    const double gd = std::tan(pi * std::min(cutoff, 0.45 * sampleRate) / sampleRate);
    const double r = std::numbers::sqrt2;
    g = static_cast<float>(gd);
    a = static_cast<float>(r + gd);
    h = static_cast<float>(1.0 / (1.0 + gd * (r + gd)));
}

// ---- Effect slot --------------------------------------------------------------------------------------------

void EffectSlot::prepare(double sampleRate)
{
    fs = sampleRate;
    for (auto& l : lines)
        l.assign(length, 0.0f);
    coefficients.set(9000.0, fs);
    active = FxOff;
    reset();
}

void EffectSlot::reset()
{
    for (auto& l : lines)
        std::fill(l.begin(), l.end(), 0.0f);
    writeAt = 0;
    for (auto& f : filters)
        f = {};
    phase = fastPhase = 0;
    fade = 0;
    feedback = 0;
    primed = false;
    mixRamp = {};
    tremLeft = {};
    tremRight = {};
}

float EffectSlot::read(int line, float delaySamples) const
{
    // Four-point Hermite interpolation; the shortest delay of all effects is above two samples.
    const float position = static_cast<float>(writeAt + length) - delaySamples;
    const auto whole = static_cast<int>(position);
    const float t = position - static_cast<float>(whole);
    const auto& l = lines[line];
    const auto at = [&](int i) { return l[static_cast<size_t>((whole + i) & (length - 1))]; };
    const float a = at(-1), b = at(0), c = at(1), d = at(2);
    const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * d, c3 = 0.5f * (d - a) + 1.5f * (b - c);
    return b + t * (c1 + t * (c2 + t * c3));
}

void EffectSlot::process(float* audio, int n, int type, double speed, double depth, double mix)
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

    // ---- Modulation at the end of this control step ----
    const double rate = fxRateHz(active, speed);
    currentRate = rate;
    phase = advancePhase(phase, rate * dt);
    fastPhase = advancePhase(fastPhase, rate * 10.0 * dt); // P6 Ensemble: 6 Hz against 0.6 Hz
    const double tri = triangle(phase), sin = sine(phase);
    double ms[3] {};
    int taps = 2;
    double gainL = 1, gainR = 1;
    switch (active)
    {
        case FxJ6Chorus1:
        case FxJ6Chorus2:
            ms[0] = std::max(0.5, 3.3 + 3.8 * depth * tri);
            ms[1] = std::max(0.5, 3.3 - 3.8 * depth * tri);
            break;
        case FxJ6Chorus12:
            ms[0] = 3.3 + 0.4 * depth * sin;
            ms[1] = 3.3 - 0.4 * depth * sin;
            break;
        case FxP6Chorus:
            ms[0] = std::max(1.0, 6.0 + 6.0 * depth * tri);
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
                              * (1.5 * sine(advancePhase(phase, i / 3.0)) + 0.25 * sine(advancePhase(fastPhase, i / 3.0)));
            taps = 3;
            break;
        case FxCsChorus:
            ms[0] = std::max(0.5, 4.0 + 4.0 * depth * sin);
            ms[1] = std::max(0.5, 4.0 - 4.0 * depth * sin);
            gainL = 1.0 - 0.2 * depth * (1.0 + sin) / 2.0;
            gainR = 1.0 - 0.2 * depth * (1.0 - sin) / 2.0;
            break;
        case FxCsTremolo:
            ms[0] = 2.0 + depth * sin;
            ms[1] = 2.0 - depth * sin;
            gainL = 0.6 * (1.0 - depth * (1.0 + sin) / 2.0);
            gainR = 0.6 * (1.0 - depth * (1.0 - sin) / 2.0);
            break;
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
    auto left = tremLeft.to(gainL, n), right = tremRight.to(gainR, n);
    const bool ownChannel = active == FxCsChorus || active == FxCsTremolo;

    for (int i = 0; i < n; ++i)
    {
        const float xl = audio[2 * i], xr = audio[2 * i + 1];
        const float mono = 0.5f * (xl + xr);
        lines[0][static_cast<size_t>(writeAt)] = ownChannel ? xl : (active == FxP6Phase ? mono + 0.3f * feedback : mono);
        if (ownChannel)
            lines[1][static_cast<size_t>(writeAt)] = xr;

        float w[3] {};
        for (int k = 0; k < taps; ++k)
        {
            delays[k] += steps[k];
            w[k] = filters[k].process(read(ownChannel ? k : 0, delays[k]), coefficients);
        }
        writeAt = (writeAt + 1) & (length - 1);

        float yl = xl, yr = xr;
        switch (active)
        {
            case FxP6Chorus:
                yl += w[0];
                yr -= w[0];
                break;
            case FxP6Phase:
                feedback = w[0];
                yl += w[0];
                yr += w[0];
                break;
            case FxP6Ensemble:
                yl += 0.7f * (w[0] + 0.5f * w[1]);
                yr += 0.7f * (w[2] + 0.5f * w[1]);
                break;
            case FxCsChorus:
            case FxCsTremolo:
                yl = (xl + w[0]) * left.next();
                yr = (xr + w[1]) * right.next();
                break;
            default:
                yl += 1.12f * w[0];
                yr += 1.12f * w[1];
                break;
        }
        const float share = wetShare.next();
        audio[2 * i] = (1.0f - share) * xl + share * yl;
        audio[2 * i + 1] = (1.0f - share) * xr + share * yr;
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

void LayerEffects::prepare(double sampleRate)
{
    fs = sampleRate;
    for (auto& s : slots)
        s.prepare(fs);
    delay.prepare(fs);
    ringPhase = 0;
    resPhase = 0;
    ringEnvelope = 0;
    ringStage = 0;
    ringFade = resFade = 0;
    ringLast = 0;
    reset();
}

void LayerEffects::reset()
{
    for (auto& s : slots)
        s.reset();
    delay.reset();
    std::memset(resState, 0, sizeof(resState));
    resPrimed = false;
    ringDepthRamp = {};
    resMixRamp = {};
    levelLeft = {};
    levelRight = {};
    quiet = 0;
    idle = true;
}

void LayerEffects::processRing(float* audio, int n, const EffectParams& p)
{
    const double dt = n / fs;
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
        ringPhase += frequency / fs;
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
            std::memset(resState, 0, sizeof(resState));
        resPrimed = false;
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
        const float m = mix.next() * fade;
        for (int ch = 0; ch < 2; ++ch)
        {
            const F4 x(audio[2 * i + ch]);
            const F4 hp = (x - (damp + g) * s1[ch] - s2[ch]) * h;
            const F4 v1 = g * hp, bp = v1 + s1[ch];
            s1[ch] = bp + v1;
            const F4 v2 = g * bp;
            s2[ch] = v2 + v2 + s2[ch];
            float lane[4];
            (damp * bp).store(lane);
            audio[2 * i + ch] = (1.0f - m) * audio[2 * i + ch] + 1.5f * m * (lane[0] + lane[1] + lane[2]);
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
    for (int k = 0; k < 2; ++k)
        slots[k].settle(p.fxType[k]);
    ringFade = p.ringOn ? 1.0 : 0.0;
    resFade = p.resOn ? 1.0 : 0.0;
}

void LayerEffects::process(float* audio, int n, const EffectParams& p, bool inputSilent)
{
    if (idle)
        settle(p);
    if (inputSilent && idle)
        return;
    idle = false;

    processRing(audio, n, p);
    processResonators(audio, n, p);
    for (int k = 0; k < 2; ++k)
        if (slots[k].isActive(p.fxType[k]))
            slots[k].process(audio, n, p.fxType[k], p.fxSpeed[k], p.fxDepth[k], p.fxMix[k]);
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
    const double longest = 0.02 + (delay.isActive(p.dlyOn) ? 0.06 + std::max(p.dlySeconds, delay.delaySamples() / fs) : 0.0);
    if (static_cast<double>(quiet) > longest * fs)
    {
        reset();
        std::memset(audio, 0, sizeof(float) * 2 * static_cast<size_t>(n));
    }
}

} // namespace polysub
