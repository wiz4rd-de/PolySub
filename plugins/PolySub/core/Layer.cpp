#include "Layer.h"

#include <cstring>
#include <limits>

namespace polysub
{

namespace
{
constexpr double pi = std::numbers::pi;
constexpr double twoTo32 = 4294967296.0;
constexpr double freeThreshold = 0.0005;
constexpr double dampSeconds = 0.02;
constexpr double coreFadeSeconds = 0.005;
constexpr double driftSegment = 2.0;
constexpr double fcLowest = 16.0, fcHighest = 30000.0;
constexpr double bandLimit = 20000.0; ///< in front of the filter (R-E9)
constexpr double doubledBelow = 130000.0; ///< oversampled rate below which the filter runs at twice that rate
constexpr double postSineLevel = 1.25; ///< the CS-80's sine against its square (R-E10)

constexpr double feetSemitones[5] = { -24, -12, 0, 12, 24 };

double clamp01(double x) { return std::clamp(x, 0.0, 1.0); }

/** Random streams of R-E20. */
enum Stream : std::uint32_t
{
    StreamFixed = 0,
    StreamPhases = 1,
    StreamDrift = 2,
    StreamNoise = 5,
    StreamFloor = 6,
    StreamLfo = 7,
    StreamVibrato = 12,
    StreamClasses = 13
};
constexpr std::uint32_t layerVoice = 16;

/** tan(pi x) for 0 <= x < 0.5, relative error below 1e-7. */
double tanPi(double x)
{
    const double h = 0.5 * pi * x, h2 = h * h;
    const double num = h * (10395.0 + h2 * (-1260.0 + h2 * 21.0));
    const double den = 10395.0 + h2 * (-4725.0 + h2 * (210.0 - h2));
    return 2.0 * num * den / (den * den - num * num);
}
} // namespace

// ================================================================================================
// Preparation
// ================================================================================================

void Layer::prepare(int index, double sampleRate, int hostStep, int oversampling, const ParamValues& values)
{
    layerIndex = index;
    fs = sampleRate;
    step = hostStep;
    dt = step / fs;
    params = &values;
    const auto l = static_cast<std::uint32_t>(index);

    for (int j = 0; j < numVoices; ++j)
    {
        auto& v = voices[static_cast<size_t>(j)];
        v = {};
        v.freeOrder = static_cast<std::uint64_t>(j);
        const auto id = static_cast<std::uint32_t>(j);

        Random fixed;
        fixed.seed(StreamFixed, l, id);
        for (auto& s : v.spread)
            s = fixed.g();
        v.cutoffDeviation = 20.0 * fixed.g();
        v.resonanceDeviation = fixed.g();
        v.timeDeviation = fixed.g();
        v.levelDeviation = fixed.g();

        v.startPhases.seed(StreamPhases, l, id);
        for (std::uint32_t o = 0; o < 3; ++o)
        {
            v.driftRandom[o].seed(StreamDrift + o, l, id);
            v.driftTo[o] = v.driftRandom[o].u();
        }
        Random noise;
        noise.seed(StreamNoise, l, id);
        v.dsp.u[VoiceDsp::UsNoise] = noise.state;
        noise.seed(StreamFloor, l, id);
        v.dsp.u[VoiceDsp::UsFloor] = noise.state;
        for (std::uint32_t n = 0; n < numLfos; ++n)
            v.lfo[n].prepare(j / 16.0, StreamLfo + n, l, id);
    }
    for (std::uint32_t n = 0; n < numLfos; ++n)
        layerLfo[n].prepare(0.0, StreamLfo + n, l, layerVoice);

    vibratoRandom.seed(StreamVibrato, l, layerVoice);
    vibratoPhase = 0;
    vibratoHeld = vibratoRandom.u();
    vibratoValue = 0;
    vibratoRise = 0;

    classRandom.seed(StreamClasses, l, layerVoice);
    for (auto& s : classSpread)
        s = classRandom.g();
    for (int k = 0; k < 12; ++k)
    {
        classDriftFrom[k] = classDrift[k] = 0;
        classDriftTo[k] = classRandom.u();
    }
    classDriftTime = 0;
    masterPhase.fill(0);
    masterPrimed = false;

    orderCounter = numVoices;
    lastVoice = -1;
    numHeld = 0;
    soloKey = -1;
    bend = wheel = pedal1 = pedal2 = pressure = 0;
    holdPedal = holdButton = false;

    effects.prepare(fs);
    decimator.reset();
    decimatorQuiet = 1 << 20;

    dirty = true;
    coreFade = 1;
    coreChanging = false;
    monoMode = choice(lp::voiceMono);
    voiceLimit = choice(lp::voiceCount);
    activeStyle = choice(lp::fltStyle);
    activeFilter = resolveFilter(activeStyle, choice(lp::fltMode));
    setOversampling(oversampling);
}

void Layer::setOversampling(int oversampling)
{
    os = oversampling;
    const double fo = os * fs;
    effects.setSourceRate(fo);
    logUnit = std::log2(440.0 * twoTo32 / fo);
    kernel.numSamples = step * os;
    kernel.oversampling = os;
    const double g = std::tan(pi * 5.0 / fo);
    kernel.dcCoefficient = static_cast<float>(g / (1.0 + g));
    kernel.bandG = static_cast<float>(std::tan(pi * bandLimit / fo));
    kernel.filterRate = fo < doubledBelow ? 2 : 1;
    fFilter = kernel.filterRate * fo;
    const double gFilter = std::tan(pi * 5.0 / fFilter);
    kernel.filterDcCoefficient = static_cast<float>(gFilter / (1.0 + gFilter));
    kernel.logFcMin = static_cast<float>(std::log2(fcLowest / fFilter));
    kernel.logFhMin = static_cast<float>(std::log2(5.0 / fo));
    kernel.logFhMax = static_cast<float>(std::log2(0.45));

    // Pink noise at the host rate: poles two octaves apart from 12 Hz, a zero one octave above each.
    double energy = 0;
    double state[numPinkSections] {};
    double frequency = 12.0;
    for (size_t k = 0; k < numPinkSections; ++k)
    {
        kernel.pinkPole[k] = static_cast<float>(std::exp(-2.0 * pi * frequency / fs));
        kernel.pinkZero[k] = static_cast<float>(std::exp(-2.0 * pi * 2.0 * frequency / fs));
        frequency *= 4.0;
    }
    const int length = static_cast<int>(0.2 * fs);
    for (int i = 0; i < length; ++i)
    {
        double x = i == 0 ? 1.0 : 0.0;
        for (size_t k = 0; k < numPinkSections; ++k)
        {
            const double pole = static_cast<double>(kernel.pinkPole[k]), zero = static_cast<double>(kernel.pinkZero[k]);
            const double y = x + (pole - zero) * state[k];
            state[k] = x + pole * state[k];
            x = y;
        }
        energy += x * x;
    }
    kernel.whiteGain = static_cast<float>(0.4 * std::numbers::sqrt3);
    kernel.pinkGain = static_cast<float>(1.0 / std::sqrt(energy));

    silence();
}

void Layer::silence()
{
    for (auto& v : voices)
        if (v.active)
            freeVoice(v);
    clearKeys();
    effects.reset();
    decimator.reset();
    decimatorQuiet = 1 << 20;
    coreFade = 1;
    coreChanging = false;
}

void Layer::clearKeys()
{
    numHeld = 0;
    soloKey = -1;
}

void Layer::onParamChange(int local)
{
    dirty = true;
    if (local == lp::voiceMono)
    {
        const int mode = choice(lp::voiceMono);
        if (mode != monoMode)
        {
            monoMode = mode;
            for (auto& v : voices)
                if (v.active && v.keyDown)
                    releaseVoice(v, v.releaseVelocity);
            clearKeys();
        }
    }
    else if (local == lp::voiceCount)
    {
        voiceLimit = choice(lp::voiceCount);
        for (int j = voiceLimit; j < numVoices; ++j)
            if (auto& v = voices[static_cast<size_t>(j)]; v.active)
                releaseVoice(v, v.releaseVelocity, true);
    }
}

// ================================================================================================
// Derived values
// ================================================================================================

void Layer::refreshDerived()
{
    auto& d = derived;
    d.numActiveSlots = 0;
    std::memset(d.dstUsed, 0, sizeof(d.dstUsed));
    for (int n = 0; n < numSlots; ++n)
    {
        const int src = choice(lp::mx(n, lp::SlotSrc)), dst = choice(lp::mx(n, lp::SlotDst));
        const double amount = value(lp::mx(n, lp::SlotAmt));
        if (src == SrcNone || dst == DstNone || amount == 0)
            continue;
        const double size = curvePow(std::abs(amount), choice(lp::mx(n, lp::SlotCurve)));
        d.slots[d.numActiveSlots++] = { src, dst, amount < 0 ? -size : size };
        d.dstUsed[dst] = true;
    }

    d.anyDivider = false;
    for (int o = 0; o < 3; ++o)
    {
        d.semitones[o] = feetSemitones[choice(lp::osc(o, lp::OscFeet))] + value(lp::osc(o, lp::OscSemi));
        d.follows[o] = o == 0 || on(lp::osc(o, lp::OscKbd));
        const int style = choice(lp::osc(o, lp::OscStyle));
        if (o > 0 && on(lp::osc(o, lp::OscLow)))
            d.semitones[o] -= lowRangeSemitones(style);
        d.anyDivider = d.anyDivider || static_cast<Style>(style) == Style::PS;

        const auto& data = oscStyle(style);
        kernel.dutyMin[o] = static_cast<float>(1.0 - data.pwMax);
        kernel.levels[o] = data.levels;
        kernel.waves[o] = (on(lp::osc(o, lp::OscSaw)) ? WaveSaw : 0) | (on(lp::osc(o, lp::OscPulse)) ? WavePulse : 0)
                          | (on(lp::osc(o, lp::OscTri)) ? WaveTri : 0) | (on(lp::osc(o, lp::OscSine)) ? WaveSine : 0);
    }
    kernel.sync = on(lp::oscSync);
    kernel.subTwo = choice(lp::subOct) == 1;
    kernel.pink = choice(lp::noiseColor) == 1;

    d.oscLfoCents = 1200.0 * curvePow(value(lp::oscLfoDepth), choice(lp::oscLfoCurve));
    d.fltLfoOctaves = 5.0 * curvePow(value(lp::fltLfoDepth), choice(lp::fltLfoCurve));
    d.ampLfoDepth = curvePow(value(lp::ampLfoDepth), choice(lp::ampLfoCurve));
    const int vibCurve = choice(lp::vibCurve);
    d.vibDepth = 1200.0 * curvePow(value(lp::vibDepth), vibCurve);
    d.vibWheel = 1200.0 * curvePow(value(lp::vibWheel), vibCurve);
    d.vibPress = 1200.0 * curvePow(value(lp::vibPress), vibCurve);

    for (int n = 0; n < numEnvs; ++n)
    {
        const int style = choice(lp::env(n, lp::EnvStyle));
        d.envLimit[n][0] = envAttackLimit(style);
        d.envLimit[n][1] = d.envLimit[n][2] = envDecayLimit(style);
        d.envBase[n][0] = envAttackTime(style, value(lp::env(n, lp::EnvAttack)));
        d.envBase[n][1] = envDecayTime(style, value(lp::env(n, lp::EnvDecay)));
        d.envBase[n][2] = envDecayTime(style, value(lp::env(n, lp::EnvRelease)));
    }
    for (int n = 0; n < numLfos; ++n)
    {
        const int style = choice(lp::lfo(n, lp::LfoStyle));
        d.lfoRate[n] = lfoRateHz(style, value(lp::lfo(n, lp::LfoRate)));
        d.lfo[n].style = style;
        d.lfo[n].delaySeconds = lfoDelaySeconds(style, value(lp::lfo(n, lp::LfoDelay)));
        d.lfo[n].wave = choice(lp::lfo(n, lp::LfoWave));
        d.lfo[n].peak = lfoPeak(style, d.lfo[n].wave);
        d.lfo[n].lag = on(lp::lfo(n, lp::LfoLag));
    }
    d.logCutoff = std::log2(value(lp::fltCutoff));
    d.logHighpass = std::log2(value(lp::hpfCutoff));
    d.filter = resolveFilter(choice(lp::fltStyle), choice(lp::fltMode));

    refreshNeeded();
}

/** Which modulators have a listener; the others are skipped (SPEC.md §9.1). */
void Layer::refreshNeeded()
{
    auto& need = derived.srcNeeded;
    if (computeEverything)
    {
        std::fill(std::begin(need), std::end(need), true);
        return;
    }
    std::fill(std::begin(need), std::end(need), false);
    need[SrcEnv1] = need[SrcEnv2] = true;
    for (int i = 0; i < derived.numActiveSlots; ++i)
        need[derived.slots[i].src] = true;
    if (derived.oscLfoCents != 0 || derived.fltLfoOctaves != 0 || derived.ampLfoDepth != 0)
        need[SrcLfo1] = true;
    for (int o = 0; o < 3; ++o)
        if (const int s = choice(lp::osc(o, lp::OscPwmSrc)); s == 1 || s == 2)
            need[s == 1 ? SrcLfo1 : SrcLfo2] = true;

    const auto needTrigger = [&](int trigger)
    {
        if (trigger >= 2)
            need[SrcLfo1 + trigger - 2] = true;
    };
    for (int pass = 0; pass < 6; ++pass)
    {
        if (need[SrcLag])
            need[choice(lp::lagSrc)] = true;
        for (int n = 0; n < numTracks; ++n)
            if (need[SrcTrack1 + n])
                need[choice(lp::trkSrc(n))] = true;
        for (int n = 0; n < numLfos; ++n)
            if (need[SrcLfo1 + n] && derived.lfo[n].wave == Lfo::waveSample)
                need[choice(lp::lfo(n, lp::LfoSampleSrc))] = true;
        for (int n = 0; n < numEnvs; ++n)
            if (need[SrcEnv1 + n])
                needTrigger(choice(lp::env(n, lp::EnvTrig)));
        for (int n = 0; n < numRamps; ++n)
            if (need[SrcRamp1 + n])
                needTrigger(choice(lp::ramp(n, lp::RampTrig)));
    }
}

// ================================================================================================
// Notes and voices (R-E15, R-E16)
// ================================================================================================

bool Layer::accepts(int key) const
{
    const int sounding = key + static_cast<int>(targetValue(lp::layerTranspose));
    return key >= 0 && key <= 127 && sounding >= 0 && sounding <= 127;
}

int Layer::findHeld(int key) const
{
    for (int i = 0; i < numHeld; ++i)
        if (held[static_cast<size_t>(i)].key == key)
            return i;
    return -1;
}

void Layer::removeHeld(int index)
{
    for (int i = index; i + 1 < numHeld; ++i)
        held[static_cast<size_t>(i)] = held[static_cast<size_t>(i + 1)];
    --numHeld;
}

int Layer::pickKey() const
{
    if (numHeld == 0)
        return -1;
    int best = numHeld - 1; // Last
    const int priority = choice(lp::voicePriority);
    if (priority != 0)
        for (int i = 0; i < numHeld; ++i)
        {
            const int key = held[static_cast<size_t>(i)].key, bestKey = held[static_cast<size_t>(best)].key;
            if (priority == 1 ? key < bestKey : key > bestKey)
                best = i;
        }
    return best;
}

void Layer::noteOn(int key, double velocity, bool fromArp)
{
    if (!accepts(key))
        return;

    // A key that the pedal still holds counts as the latest one, except in Shared, where it keeps its turn.
    const bool shared = monoMode == sharedMode;
    int again = findHeld(key);
    if (again >= 0 && !shared)
    {
        removeHeld(again);
        again = -1;
    }
    const bool detached = numHeld == (again >= 0 ? 1 : 0);
    if (shared && fromArp) // the arpeggiator plays one key at a time, also where a note overlaps the next
        for (int i = numHeld - 1; i >= 0; --i)
            if (held[static_cast<size_t>(i)].arp && i != again)
            {
                removeHeld(i);
                again -= i < again ? 1 : 0;
            }
    if (numHeld == static_cast<int>(held.size()))
        removeHeld(0);
    held[static_cast<size_t>(again >= 0 ? again : numHeld++)] = { key, velocity, true, fromArp };

    if (detached && on(lp::voiceDamp))
        for (auto& v : voices)
            if (v.active && !v.keyDown)
            {
                v.damped = true;
                v.env[1].forceRelease();
            }

    if (shared)
    {
        shareVoices(key, detached);
        return;
    }
    if (monoMode != 0)
    {
        const auto& pick = held[static_cast<size_t>(pickKey())];
        if (pick.key == key) // otherwise a key with priority keeps sounding
            startMono(key, velocity, detached, !detached && on(lp::voiceLegato));
        return;
    }

    layerNoteStart(detached);
    const bool useChord = on(lp::voiceChord);
    for (int i = 0; i < (useChord ? chord.size : 1); ++i)
    {
        const int note = key + (useChord ? chord.offsets[static_cast<size_t>(i)] : 0);
        if (!accepts(note))
            continue;
        startVoice(allocate(note), key, note, velocity, detached, 0.0, 1.0);
    }
}

void Layer::noteOff(int key, double releaseVelocity, bool fromArp)
{
    const int index = findHeld(key);
    if (index < 0)
        return;
    if (!fromArp && hasHold())
    {
        held[static_cast<size_t>(index)].physical = false;
        return;
    }
    removeHeld(index);
    releaseKey(key, releaseVelocity);
}

void Layer::releaseKey(int key, double releaseVelocity)
{
    if (monoMode == 0 || monoMode == sharedMode)
    {
        bool released = false;
        for (auto& v : voices)
            if (v.active && v.keyDown && v.key == key)
            {
                releaseVoice(v, releaseVelocity);
                released = true;
            }
        if (monoMode == 0 || !released)
            return;
        // The voices go to the keys that have waited for one; without such a key they fade.
        for (int i = 0; i < numHeld; ++i)
        {
            const int waiting = held[static_cast<size_t>(i)].key;
            if (std::none_of(voices.begin(), voices.end(),
                             [waiting](const Voice& v) { return v.active && v.keyDown && v.key == waiting; }))
            {
                shareVoices(-1, false);
                return;
            }
        }
        return;
    }
    if (key != soloKey)
        return;
    if (const int next = pickKey(); next >= 0)
    {
        const auto& k = held[static_cast<size_t>(next)];
        startMono(k.key, k.velocity, false, on(lp::voiceLegato));
        return;
    }
    soloKey = -1;
    for (auto& v : voices)
        if (v.active && v.keyDown)
            releaseVoice(v, releaseVelocity);
}

void Layer::startMono(int key, double velocity, bool detached, bool legatoMove)
{
    const bool unison = monoMode == 2;
    const int count = unison ? std::min(static_cast<int>(value(lp::voiceUniVoices)), voiceLimit) : 1;
    const bool useChord = unison && on(lp::voiceChord);
    soloKey = key;

    // A legato move needs voices that still sound; otherwise it is a note start.
    legatoMove = legatoMove && voices[0].active && voices[0].keyDown;
    if (!legatoMove)
        layerNoteStart(detached);

    for (int j = count; j < numVoices; ++j)
        if (auto& v = voices[static_cast<size_t>(j)]; v.active && v.keyDown)
            releaseVoice(v, 0.5);

    const bool glides = choice(lp::glideMode) == 1 || (choice(lp::glideMode) == 2 && !detached);
    for (int i = 0; i < count; ++i)
    {
        const int note = key + (useChord ? chord.offsets[static_cast<size_t>(i % chord.size)] : 0);
        auto& v = voices[static_cast<size_t>(i)];
        if (!accepts(note))
        {
            if (v.active && v.keyDown)
                releaseVoice(v, 0.5);
            continue;
        }
        const double cents = count > 1 ? value(lp::voiceUniDetune) * (2.0 * i / (count - 1) - 1.0) : 0.0;
        const double gain = 1.0 / std::sqrt(count);
        if (legatoMove && v.active)
        {
            v.unisonCents = cents;
            v.unisonGain = gain;
            moveVoice(v, key, note, glides);
        }
        else
            startVoice(i, key, note, velocity, detached, cents, gain);
    }
}

/** Shared: all voices for the held keys, first come, first served. A key keeps the voices it has as far as its
    share allows. `pressed` starts all of its voices, the other keys only those that they gain. */
void Layer::shareVoices(int pressed, bool detached)
{
    const int count = voiceLimit, keys = std::min(numHeld, count);
    if (keys == 0)
        return;
    const auto shareOf = [=](int turn) { return count / keys + (turn < count % keys ? 1 : 0); };

    std::array<int, numVoices> turnOf {}, numOwned {};
    std::array<bool, numVoices> gained {};
    turnOf.fill(-1);
    for (const bool gains : { false, true })
        for (int turn = 0; turn < keys; ++turn)
            for (int j = 0; j < count && numOwned[static_cast<size_t>(turn)] < shareOf(turn); ++j)
            {
                const auto k = static_cast<size_t>(j);
                const auto& v = voices[k];
                const bool has = v.active && v.keyDown && v.key == held[static_cast<size_t>(turn)].key;
                if (turnOf[k] >= 0 || !(has || gains))
                    continue;
                turnOf[k] = turn;
                gained[k] = gains;
                ++numOwned[static_cast<size_t>(turn)];
            }

    // Every voice sounds at the same level however many keys are held, so the sum stays the same.
    const double gain = 1.0 / std::sqrt(count);
    bool hasStarted = false;
    for (int turn = 0; turn < keys; ++turn)
    {
        const auto& k = held[static_cast<size_t>(turn)];
        const int share = shareOf(turn);
        int place = 0;
        for (int j = 0; j < count; ++j)
        {
            if (turnOf[static_cast<size_t>(j)] != turn)
                continue;
            const double cents = share > 1 ? value(lp::voiceUniDetune) * (2.0 * place / (share - 1) - 1.0) : 0.0;
            ++place;
            if (gained[static_cast<size_t>(j)] || k.key == pressed)
            {
                if (!hasStarted)
                    layerNoteStart(detached);
                hasStarted = true;
                startVoice(j, k.key, k.key, k.velocity, detached, cents, gain);
            }
            else
            {
                auto& v = voices[static_cast<size_t>(j)];
                v.unisonCents = cents;
                v.unisonGain = gain;
            }
        }
    }
}

int Layer::allocate(int note)
{
    const int count = voiceLimit;
    const auto at = [this](int j) -> Voice& { return voices[static_cast<size_t>(j)]; };

    for (int j = 0; j < count; ++j)
        if (at(j).active && at(j).keyDown && at(j).note == note)
            return j;

    const int mode = choice(lp::voiceAssign);
    if (mode == 1)
        for (int j = 0; j < count; ++j)
            if (at(j).lastNote == note && !(at(j).active && at(j).keyDown))
                return j;

    int best = -1;
    for (int j = 0; j < count; ++j)
        if (!at(j).active && (best < 0 || (mode != 2 && at(j).freeOrder < at(best).freeOrder)))
            best = j;
    if (best >= 0)
        return best;

    for (int j = 0; j < count; ++j)
        if (!at(j).keyDown && (best < 0 || at(j).contour < at(best).contour))
            best = j;
    if (best >= 0)
        return best;

    best = 0;
    for (int j = 1; j < count; ++j)
        if (at(j).startOrder < at(best).startOrder)
            best = j;
    return best;
}

void Layer::layerNoteStart(bool detached)
{
    if (dirty)
        refreshDerived(); // the start uses the values that are valid from this control step on
    for (int n = 0; n < numLfos; ++n)
    {
        auto& l = layerLfo[static_cast<size_t>(n)];
        const int retrigger = choice(lp::lfo(n, lp::LfoRetrig));
        if (retrigger == 2 || (retrigger == 1 && detached))
        {
            l.retrigger(value(lp::lfo(n, lp::LfoPhase)));
            l.advance(0, 0, -1, derived.lfo[n], l.held);
        }
        if (detached)
            l.startDelay();
        l.updateGain(derived.lfo[n]);
    }
    if (detached)
        effects.startRingEnvelope();
}

double Layer::uniformPhase(Voice& v, int o, double random)
{
    // In Shared the divider starts like the others: all voices of a key in phase would be up to 12 dB too loud.
    if (static_cast<Style>(choice(lp::osc(o, lp::OscStyle))) != Style::PS || monoMode == sharedMode)
        return random;
    // Divider: the phase of the master oscillator of this pitch class, divided down (R-E5).
    const int note = static_cast<int>(std::lround((derived.follows[o] ? v.note : 60) + derived.semitones[o]
                                                  + value(lp::layerTranspose)));
    const int pitchClass = ((note % 12) + 12) % 12;
    const int octavesDown = (120 + pitchClass - note) / 12;
    const double phase = std::ldexp(masterPhase[static_cast<size_t>(pitchClass)], -octavesDown);
    return phase - std::floor(phase);
}

void Layer::startVoice(int index, int key, int note, double velocity, bool detached, double unisonCents, double gain)
{
    auto& v = voices[static_cast<size_t>(index)];
    const bool wasFree = !v.active;
    const bool single = wasFree || detached; // the Single condition of R-E11

    v.active = true;
    v.keyDown = true;
    v.key = key;
    v.note = v.lastNote = note;
    v.startOrder = ++orderCounter;
    v.quietSteps = 0;
    v.fading = false;
    v.fadeOut = 1;
    v.damped = false;
    v.unisonCents = unisonCents;
    v.unisonGain = gain;
    v.velocity = velocity;
    v.releaseVelocity = 0;
    v.polyPressure = -1;
    lastVoice = index;

    if (wasFree)
    {
        v.sums.fill(0);
        v.dsp.clearBlep();
        for (int o = 0; o < 3; ++o)
        {
            const double phase = uniformPhase(v, o, 0.5 * (v.startPhases.u() + 1.0));
            v.dsp.u[VoiceDsp::UsPhase1 + o] =
                static_cast<std::uint32_t>(static_cast<std::uint64_t>(phase * twoTo32) & 0xffffffffu);
            const bool high = phase < static_cast<double>(v.dsp.f[VoiceDsp::FsDuty + o]);
            v.dsp.u[VoiceDsp::UsHigh1 + o] = high ? ~0u : 0u;
        }
        v.snap = true;
    }

    const int glideMode = choice(lp::glideMode);
    moveVoice(v, key, note, glideMode == 1 || (glideMode == 2 && !detached));

    for (int n = 0; n < numEnvs; ++n)
    {
        auto& e = v.env[n];
        const int trigger = choice(lp::env(n, lp::EnvTrig));
        // An envelope that is already releasing is started in any case: the note would be silent without.
        const bool starts = trigger == 1 || (trigger == 0 && (single || e.segment == Envelope::Segment::Release));
        e.keyUp = false;
        if (starts)
            e.start(on(lp::env(n, lp::EnvReset)));
    }
    for (int n = 0; n < numRamps; ++n)
    {
        const int trigger = choice(lp::ramp(n, lp::RampTrig));
        if (trigger == 1 || (trigger == 0 && single))
            v.ramp[n].start();
    }
    for (int n = 0; n < numLfos; ++n)
    {
        auto& l = v.lfo[n];
        const int retrigger = choice(lp::lfo(n, lp::LfoRetrig));
        if (retrigger == 2 || (retrigger == 1 && wasFree))
        {
            l.retrigger(value(lp::lfo(n, lp::LfoPhase)));
            l.advance(0, 0, -1, derived.lfo[n], l.held);
        }
        if (wasFree)
            l.startDelay();
        l.updateGain(derived.lfo[n]);
    }

    refreshSources(v);
    if (!v.hasPlayed || (on(lp::lagLegato) && single))
    {
        v.lag.jump(v.sources[static_cast<size_t>(choice(lp::lagSrc))]);
        refreshSources(v);
    }
    v.hasPlayed = true;
}

void Layer::moveVoice(Voice& v, int key, int note, bool glides)
{
    v.key = key;
    v.note = v.lastNote = note;
    if (glides && v.hasPlayed)
        v.glide.setTarget(note);
    else
        v.glide.jump(note);
    v.nk = on(lp::glideGliss) ? std::round(v.glide.value) : v.glide.value;
}

void Layer::releaseVoice(Voice& v, double releaseVelocity, bool damp)
{
    v.keyDown = false;
    v.releaseVelocity = releaseVelocity;
    for (int n = 0; n < numEnvs; ++n)
        v.env[n].release(static_cast<EnvMode>(choice(lp::env(n, lp::EnvMode))));
    if (damp)
    {
        v.damped = true;
        v.env[1].forceRelease();
    }
}

void Layer::freeVoice(Voice& v)
{
    v.active = false;
    v.keyDown = false;
    v.freeOrder = ++orderCounter;
    v.contour = 0;
    v.gate = 0;
    v.quietSteps = 0;
    v.fading = false;
    v.fadeOut = 1;
    v.damped = false;
    for (auto& e : v.env)
    {
        e.level = 0;
        if (e.segment != Envelope::Segment::Idle)
            e.segment = Envelope::Segment::Release;
    }
    v.dsp.clearFilter();
    v.last.fill(0);
}

void Layer::setHold(bool pedal, bool button)
{
    holdPedal = pedal;
    holdButton = button;
    if (hasHold())
        return;
    for (int i = numHeld - 1; i >= 0; --i)
        if (i < numHeld && !held[static_cast<size_t>(i)].physical)
        {
            const int key = held[static_cast<size_t>(i)].key;
            removeHeld(i);
            releaseKey(key, 0.5);
        }
}

void Layer::allNotesOff()
{
    holdPedal = holdButton = false;
    clearKeys();
    for (auto& v : voices)
        if (v.active && v.keyDown)
            releaseVoice(v, 0.5);
}

void Layer::polyPressure(int key, double amount)
{
    for (auto& v : voices)
        if (v.active && v.keyDown && v.key == key)
            v.polyPressure = amount;
}

void Layer::fadeAllVoices()
{
    clearKeys();
    for (auto& v : voices)
        if (v.active)
        {
            v.keyDown = false;
            v.fading = true;
        }
}

int Layer::numSounding() const
{
    int n = 0;
    for (const auto& v : voices)
        n += v.active ? 1 : 0;
    return n;
}

// ================================================================================================
// Control step
// ================================================================================================

void Layer::sumMatrix(Voice& v) const
{
    v.sums.fill(0);
    for (int i = 0; i < derived.numActiveSlots; ++i)
    {
        const auto& s = derived.slots[i];
        v.sums[static_cast<size_t>(s.dst)] += s.amount * v.sources[static_cast<size_t>(s.src)];
    }
}

double Layer::lockedPhase(int n, const StepClock& clock) const
{
    if (!clock.running || !on(lp::lfo(n, lp::LfoSync)) || choice(lp::lfo(n, lp::LfoRetrig)) != 0)
        return -1;
    const double cycles = clock.ppq / divisionQuarters[choice(lp::lfo(n, lp::LfoDiv))];
    return cycles - std::floor(cycles);
}

double Layer::lfoHz(int n, const Voice* v, const StepClock& clock) const
{
    if (on(lp::lfo(n, lp::LfoSync)))
        return clock.bpm / (60.0 * divisionQuarters[choice(lp::lfo(n, lp::LfoDiv))]);
    double f = derived.lfoRate[n];
    if (const int d = DstLfo1Rate + 2 * n; v != nullptr && derived.dstUsed[d])
        f *= fastExp2(4.0 * v->sums[static_cast<size_t>(d)]);
    return std::clamp(f, 0.01, 200.0);
}

void Layer::advanceLayerModulators(const StepClock& clock)
{
    // ---- Vibrato ----
    vibratoPhase += value(lp::vibRate) * dt;
    bool wrapped = false;
    if (vibratoPhase >= 1.0)
    {
        vibratoPhase -= std::floor(vibratoPhase);
        wrapped = true;
    }
    static constexpr int shapes[3] = { 1, 0, 4 };
    const int wave = choice(lp::vibWave);
    if (wave == 3)
    {
        if (wrapped)
            vibratoHeld = vibratoRandom.u();
        vibratoValue = vibratoHeld;
    }
    else
        vibratoValue = lfoShape(shapes[wave], vibratoPhase);

    double touch = std::max(wheel, pressure);
    for (const auto& v : voices)
        if (v.active)
            touch = std::max(touch, v.polyPressure);
    const double rise = value(lp::vibRise);
    vibratoRise = touch <= 0 ? 0.0 : (rise <= dt ? 1.0 : std::min(1.0, vibratoRise + dt / rise));

    // ---- LFOs of the layer ----
    const Voice* latest = lastVoice >= 0 ? &voices[static_cast<size_t>(lastVoice)] : nullptr;
    for (int n = 0; n < numLfos; ++n)
    {
        if (!derived.srcNeeded[SrcLfo1 + n] || choice(lp::lfo(n, lp::LfoScope)) != 1)
            continue;
        const double sampled = latest != nullptr ? sampledValue(n, latest->sources) : 0.0;
        layerLfo[static_cast<size_t>(n)].advance(dt, lfoHz(n, latest, clock), lockedPhase(n, clock), derived.lfo[n],
                                                 sampled);
    }
}

double Layer::classDeviation(int k) const
{
    const auto& data = oscStyle(static_cast<int>(Style::PS));
    return variation * (data.spread * classSpread[k] + data.drift * classDrift[k]);
}

void Layer::advanceMasters()
{
    if (!derived.anyDivider)
    {
        masterPrimed = false;
        return;
    }
    classDriftTime += dt;
    if (classDriftTime >= driftSegment)
    {
        classDriftTime -= driftSegment;
        for (int k = 0; k < 12; ++k)
        {
            classDriftFrom[k] = classDriftTo[k];
            classDriftTo[k] = classRandom.u();
        }
    }
    const double part = classDriftTime / driftSegment;
    const double shared = value(lp::layerDetune) + masterTune;
    for (int k = 0; k < 12; ++k)
    {
        classDrift[k] = classDriftFrom[k] + (classDriftTo[k] - classDriftFrom[k]) * part;
        const double cents = shared + patch(pp::scale(k)) + classDeviation(k);
        const double f = 440.0 * fastExp2((120.0 + k - 69.0 + cents / 100.0) / 12.0);
        const auto i = static_cast<size_t>(k);
        masterPhase[i] += 0.5 * ((masterPrimed ? masterRate[i] : f) + f) * dt;
        masterRate[i] = f;
    }
    masterPrimed = true;
}

void Layer::refreshSources(Voice& v) const
{
    auto& s = v.sources;
    const auto& need = derived.srcNeeded;
    s[SrcNone] = 0;
    s[SrcKey] = std::clamp((v.nk - 60.0) / 60.0, -1.0, 1.0);
    s[SrcLag] = v.lag.value;
    s[SrcVelocity] = v.velocity;
    s[SrcReleaseVelocity] = v.keyDown ? 0.0 : v.releaseVelocity;
    s[SrcPressure] = v.polyPressure >= 0 ? v.polyPressure : pressure;
    for (int n = 0; n < numRamps; ++n)
        s[static_cast<size_t>(SrcRamp1 + n)] = v.ramp[n].value;
    for (int n = 0; n < numEnvs; ++n)
    {
        if (!need[SrcEnv1 + n])
            continue;
        const double init = value(lp::env(n, lp::EnvInit));
        const double level =
            clamp01(value(lp::env(n, lp::EnvAmp)) + v.sums[static_cast<size_t>(DstEnv1Delay + 5 * n + 4)]);
        s[static_cast<size_t>(SrcEnv1 + n)] = level * (v.env[n].level * (1.0 + init) - init);
    }
    for (int n = 0; n < numLfos; ++n)
    {
        if (!need[SrcLfo1 + n])
            continue;
        const bool ofLayer = choice(lp::lfo(n, lp::LfoScope)) == 1;
        const auto& sums = ofLayer && lastVoice >= 0 ? voices[static_cast<size_t>(lastVoice)].sums : v.sums;
        const double level =
            clamp01(value(lp::lfo(n, lp::LfoAmp)) + sums[static_cast<size_t>(DstLfo1Rate + 2 * n + 1)]);
        const auto& l = ofLayer ? layerLfo[static_cast<size_t>(n)] : v.lfo[n];
        s[static_cast<size_t>(SrcLfo1 + n)] = l.output(level);
        if (n == 0)
            v.tremolo = l.centred(level);
        if (n < 2)
            v.widening[static_cast<size_t>(n)] = l.raised(level);
    }
    s[SrcVibrato] = vibratoValue;
    s[SrcBend] = bend;
    s[SrcWheel] = wheel;
    s[SrcPedal1] = pedal1;
    s[SrcPedal2] = pedal2;
    applyForcedSources(v);
    for (int n = 0; n < numTracks; ++n)
    {
        if (!need[SrcTrack1 + n])
            continue;
        int input = choice(lp::trkSrc(n));
        const double x = s[static_cast<size_t>(input)], peak = lfoPeakOf(input);
        if (input == SrcLag)
            input = choice(lp::lagSrc);
        const bool envelope = input >= SrcEnv1 && input <= SrcEnv5;
        const bool bipolar = input == SrcKey || input == SrcBend || (input >= SrcLfo1 && input <= SrcVibrato);
        double points[5];
        for (int p = 0; p < 5; ++p)
            points[p] = value(lp::trkPoint(n, p));
        s[static_cast<size_t>(SrcTrack1 + n)] = trackingValue(
            points, peak > 0 ? x / peak : (envelope ? clamp01(x) : (bipolar ? 0.5 * (x + 1.0) : x)));
    }
    applyForcedSources(v);
}

/** lfoPeak behind a source, also through the lag; 0 for everything else. */
double Layer::lfoPeakOf(int source) const
{
    if (source == SrcLag)
        source = choice(lp::lagSrc);
    return source >= SrcLfo1 && source <= SrcLfo5 ? derived.lfo[source - SrcLfo1].peak : 0.0;
}

/** Input of the Sample waveform; an LFO that reaches above 1 is scaled down so that its whole shape fits. */
double Layer::sampledValue(int n, const std::array<double, numSources>& sources) const
{
    const int source = choice(lp::lfo(n, lp::LfoSampleSrc));
    return sources[static_cast<size_t>(source)] / std::max(1.0, lfoPeakOf(source));
}

/** Test interface. */
void Layer::applyForcedSources(Voice& v) const
{
    if (forceSources)
        for (size_t i = 0; i < forced.size(); ++i)
            if (!std::isnan(forced[i]))
                v.sources[i] = forced[i];
    if (forceSources && !std::isnan(forced[SrcLfo1]))
        v.tremolo = forced[SrcLfo1];
    for (size_t n = 0; forceSources && n < v.widening.size(); ++n)
        if (const double x = forced[SrcLfo1 + n]; !std::isnan(x))
            v.widening[n] = 0.5 * (x + 1.0);
}

void Layer::advanceVoice(Voice& v, const StepClock& clock, Channels& out)
{
    const auto& d = derived;
    const auto& sum = v.sums;
    const auto sumOf = [&](int destination) { return sum[static_cast<size_t>(destination)]; };
    const auto now = v.sources; // of the previous control step (R-E14)
    const double tremolo = v.tremolo;
    const auto widening = v.widening;
    const double lfo1 = now[SrcLfo1], lfo2 = now[SrcLfo2], e1 = now[SrcEnv1], pressureNow = now[SrcPressure];
    const double macro3 = patch(pp::macro(2)), macro4 = patch(pp::macro(3));

    // ---- Glide, lag, ramps ------------------------------------------------------------------------------
    {
        const double seconds = std::max(1.0e-5, value(lp::glideTime));
        v.glide.advance(dt, choice(lp::glideCurve), seconds, 12.0 / seconds);
        v.nk = on(lp::glideGliss) ? std::round(v.glide.value) : v.glide.value;
    }
    if (d.srcNeeded[SrcLag])
    {
        const double input = now[static_cast<size_t>(choice(lp::lagSrc))];
        const double seconds = 0.001 * std::pow(30000.0, clamp01(value(lp::lagRate) + sumOf(DstLagRate)));
        const int mode = choice(lp::lagMode);
        if (mode == Slew::EqualTime)
        {
            if (std::abs(input - v.lag.target) > 0.001)
                v.lag.setTarget(input);
        }
        else
            v.lag.target = input;
        v.lag.advance(dt, mode, seconds, 1.0 / seconds);
    }
    for (int n = 0; n < numRamps; ++n)
        if (d.srcNeeded[SrcRamp1 + n])
            v.ramp[n].advance(dt, value(lp::ramp(n, lp::RampTime)));

    // ---- LFOs -----------------------------------------------------------------------------------------------
    bool wrapped[numLfos] {};
    for (int n = 0; n < numLfos; ++n)
    {
        if (!d.srcNeeded[SrcLfo1 + n])
            continue;
        if (choice(lp::lfo(n, lp::LfoScope)) == 0)
        {
            v.lfo[n].advance(dt, lfoHz(n, &v, clock), lockedPhase(n, clock), d.lfo[n], sampledValue(n, now));
            wrapped[n] = v.lfo[n].wrapped;
        }
        else
            wrapped[n] = layerLfo[static_cast<size_t>(n)].wrapped;
    }
    for (int n = 0; n < numRamps; ++n)
        if (const int t = choice(lp::ramp(n, lp::RampTrig));
            t >= 2 && wrapped[t - 2] && (v.keyDown || !on(lp::ramp(n, lp::RampGated))))
            v.ramp[n].start();

    // ---- Envelopes --------------------------------------------------------------------------------------------
    const bool gateMode = choice(lp::ampEnvMode) == 1;
    for (int n = 0; n < numEnvs; ++n)
    {
        if (!d.srcNeeded[SrcEnv1 + n])
            continue;
        auto& e = v.env[n];
        const int trigger = choice(lp::env(n, lp::EnvTrig));
        const bool gated = on(lp::env(n, lp::EnvGated)) || (n == 1 && !gateMode);
        if (trigger >= 2 && wrapped[trigger - 2] && (v.keyDown || !gated))
            e.start(on(lp::env(n, lp::EnvReset)));

        const auto mode = static_cast<EnvMode>(choice(lp::env(n, lp::EnvMode)));
        const int destination = DstEnv1Delay + 5 * n;
        const double common = -value(lp::env(n, lp::EnvKeyFollow)) * (v.nk - 60.0) / 36.0
                              + 0.05 * variation * v.timeDeviation;
        const auto time = [&](int which, double macro)
        {
            const double x = common + 4.0 * sumOf(destination + 1 + which) + (n < 2 ? 3.0 * macro : 0.0);
            return std::clamp(x == 0 ? d.envBase[n][which] : d.envBase[n][which] * fastExp2(x), 0.0005, d.envLimit[n][which]);
        };
        using Segment = Envelope::Segment;
        EnvTimes times;
        if (e.segment != Segment::Release)
        {
            const double delay = value(lp::env(n, lp::EnvDelay));
            times.delay = delay > 0 ? delay * fastExp2(4.0 * sumOf(destination)) : 0.0;
            times.attack = time(0, macro3);
            times.decay = time(1, macro4);
        }
        if (e.segment == Segment::Release || mode != EnvMode::Normal)
            times.release = n == 1 && v.damped ? dampSeconds : time(2, macro4);
        e.advance(dt, times, value(lp::env(n, lp::EnvSustain)), envAttackTarget(choice(lp::env(n, lp::EnvStyle))),
                  mode);
    }
    v.gate = std::clamp(v.gate + (v.keyDown ? dt : -dt) / 0.002, 0.0, 1.0);

    // ---- Drift ---------------------------------------------------------------------------------------------------
    v.driftTime += dt;
    if (v.driftTime >= driftSegment)
    {
        v.driftTime -= driftSegment;
        for (int o = 0; o < 3; ++o)
        {
            v.driftFrom[o] = v.driftTo[o];
            v.driftTo[o] = v.driftRandom[o].u();
        }
    }
    for (int o = 0; o < 3; ++o)
        v.drift[o] = v.driftFrom[o] + (v.driftTo[o] - v.driftFrom[o]) * v.driftTime / driftSegment;

    refreshSources(v);

    // ================ Audio targets ================
    const double fo = os * fs;
    const double logFo = std::log2(fo);
    const double keyDistance = std::clamp((v.nk - 60.0) / 36.0, -1.0, 1.0);
    const double low = std::max(0.0, -keyDistance), high = std::max(0.0, keyDistance);

    // ---- Cross-modulation ----
    const double sign = on(lp::xmodInvert) ? -1.0 : 1.0;
    const double xmodAmount = clamp01(value(lp::xmodOscAmt) + sumOf(DstXmod));
    const double xmodShape = sign * (on(lp::xmodContour) ? e1 : 1.0);
    const double xmodOsc = xmodAmount * xmodShape;
    const double xmodEnv = sign * value(lp::xmodEnvAmt) * e1;
    out[ChXmod] = static_cast<float>(xmodOsc);

    // ---- Pitch ----
    const double vibCents = d.vibDepth + vibratoRise * (d.vibWheel * now[SrcWheel] + d.vibPress * pressureNow);
    const double lfoSemitones = (d.oscLfoCents * lfo1 + vibCents * now[SrcVibrato]) / 100.0;
    const double envSemitones = value(lp::oscEnvDepth) * e1;
    const double bendNow = now[SrcBend];
    const double bendSemitones = bendNow * (bendNow >= 0 ? value(lp::bendUp) : value(lp::bendDown));
    const double shared = value(lp::layerDetune) + masterTune + v.unisonCents;
    const double beat = 25.0 * patch(pp::macro(5));
    std::array<double, 3> levels {};
    double levelSum = 0;
    static constexpr int pitchSwitches[2] = { lp::xmodToOsc1, lp::xmodToOsc2 };
    static constexpr int widthSwitches[2] = { lp::xmodToPw1, lp::xmodToPw2 };
    for (int o = 0; o < 3; ++o)
    {
        const int style = choice(lp::osc(o, lp::OscStyle));
        const auto& data = oscStyle(style);
        double cents = value(lp::osc(o, lp::OscFine)) + shared + (o == 1 ? beat : (o == 2 ? -beat : 0.0));
        if (d.follows[o])
            cents += patch(pp::scale(((v.note % 12) + 12) % 12));
        double st = (d.follows[o] ? v.nk : 60.0) + d.semitones[o] + value(lp::layerTranspose);
        if (static_cast<Style>(style) == Style::PS)
        {
            const int note = static_cast<int>(std::lround((d.follows[o] ? v.note : 60) + d.semitones[o]
                                                          + value(lp::layerTranspose)));
            cents += classDeviation(((note % 12) + 12) % 12);
        }
        else
            cents += variation * (data.spread * v.spread[o] + data.drift * v.drift[o]);

        if (on(lp::osc(o, lp::OscBendSw)))
            st += bendSemitones;
        if (on(lp::osc(o, lp::OscLfoSw)))
            st += lfoSemitones;
        if (on(lp::osc(o, lp::OscEnvSw)))
            st += envSemitones;
        if (o < 2 && on(pitchSwitches[o]))
            st += 48.0 * xmodEnv;
        if (o < 2)
            out[static_cast<size_t>(ChXmodPitch1 + o)] =
                static_cast<float>(crossModOctaves(style, xmodAmount) * xmodShape);
        st += 60.0 * (sumOf(DstPitch) + sumOf(DstOsc1Pitch + o)) + cents / 100.0;

        const double logPitch = (st - 69.0) / 12.0;
        const double ideal = 440.0 * fastExp2(std::min(logPitch, 12.0));
        const double f = std::clamp(ideal / (1.0 + variation * data.tauUs * 1.0e-6 * ideal), 0.01, 0.45 * fo);
        v.frequency[o] = f;
        out[static_cast<size_t>(ChInc1 + o)] = static_cast<float>(f / fo * twoTo32);
        out[static_cast<size_t>(ChPitch1 + o)] = static_cast<float>(logPitch + logUnit);

        // ---- Pulse width and level, before the share ----
        double width = value(lp::osc(o, lp::OscPw)) + sumOf(DstOsc1Pw + o);
        if (const int from = choice(lp::osc(o, lp::OscPwmSrc)); from != 0)
        {
            const double source = from == 3 ? e1 : (data.lfoWidens ? widening[static_cast<size_t>(from - 1)] : (from == 1 ? lfo1 : lfo2));
            width += value(lp::osc(o, lp::OscPwmDepth)) * source;
        }
        if (o < 2 && on(widthSwitches[o]))
            width += xmodEnv;
        out[static_cast<size_t>(ChDuty1 + o)] = static_cast<float>(0.5 + (data.pwMax - 0.5) * width);
        levels[static_cast<size_t>(o)] = clamp01(value(lp::osc(o, lp::OscLevel)) + sumOf(DstOsc1Level + o));
        if (kernel.waves[o] != 0)
            levelSum += levels[static_cast<size_t>(o)];
    }
    // ---- Levels: with a constant sum, several oscillators share the level of one ----
    const double share = on(lp::oscConstantSum) ? 1.0 / std::max(1.0, levelSum) : 1.0;
    for (int o = 0; o < 3; ++o)
        out[static_cast<size_t>(ChLevel1 + o)] = static_cast<float>(share * levels[static_cast<size_t>(o)]);
    out[ChSub] = static_cast<float>(clamp01(value(lp::subLevel) + sumOf(DstSubLevel)));
    out[ChNoise] = noiseOff ? 0.0f
                            : static_cast<float>(clamp01(value(lp::noiseLevel) + sumOf(DstNoiseLevel))
                                                 * oscStyle(choice(lp::osc(0, lp::OscStyle))).noise);

    // ---- Filters ----
    {
        const bool toFilter = on(lp::xmodToFlt);
        const double selected = choice(lp::fltEnvSrc) == 0 ? e1 : now[SrcEnv2];
        double octaves = (value(lp::fltEnvAmt) + 5.0 * patch(pp::macro(4))) * selected;
        octaves += d.fltLfoOctaves * lfo1;
        octaves += value(lp::fltKeyTrack) / 100.0 * (v.nk - 60.0) / 12.0;
        octaves += value(lp::fltVelAmt) * now[SrcVelocity];
        octaves += value(lp::bendFlt) * bendNow;
        octaves += value(lp::pressCutoff) * pressureNow;
        octaves += 3.0 * (value(lp::kbdBrillLow) * low + value(lp::kbdBrillHigh) * high);
        if (toFilter)
            octaves += 5.0 * xmodEnv;
        octaves += 5.0 * sumOf(DstCutoff) + 3.0 * patch(pp::macro(0)) + variation * v.cutoffDeviation / 1200.0;

        const double r =
            clamp01(value(lp::fltReso) + sumOf(DstResonance) + 0.5 * patch(pp::macro(1)));
        double resonance = filterResonance(activeStyle, activeFilter.core, r) * (1.0 + 0.03 * variation * v.resonanceDeviation);
        if (activeFilter.core != FilterCore::Svf)
            resonance = std::min(resonance, filterStyle(activeStyle).kLimit);
        v.resonance = resonance;
        out[ChRes] = static_cast<float>(activeFilter.core == FilterCore::Svf ? 1.0 / resonance : resonance);

        const double tune = filterTune(activeStyle, activeFilter, resonance);
        double forcedOctaves = 0;
        if (const auto* probe = probes[static_cast<size_t>(&v - voices.data())];
            probe != nullptr && probe->forceSource && toFilter)
            forcedOctaves = 5.0 * xmodOsc * static_cast<double>(probe->forcedSource);
        const double top = std::min(0.45 * fo, fcHighest);
        const double wanted = d.logCutoff + octaves;
        v.fc = std::clamp(fastExp2(wanted + forcedOctaves), fcLowest, top);
        const double fcControl = forcedOctaves == 0 ? v.fc : std::clamp(fastExp2(wanted), fcLowest, top);
        out[ChG] = static_cast<float>(tanPi(std::min(fcControl * tune, filterStyle(activeStyle).highest * fo) / fFilter));
        const double logTune = tune == 1.0 ? 0.0 : std::log2(tune);
        out[ChLogFc] = static_cast<float>(std::clamp(wanted, -40.0, 40.0) - logFo - (kernel.filterRate - 1) + logTune);

        const double wantedHp = d.logHighpass + (on(lp::hpfLink) ? octaves : 0.0) + 5.0 * sumOf(DstHpf);
        v.fh = std::clamp(fastExp2(wantedHp), 5.0, 0.45 * fo);
        out[ChHpfG] = static_cast<float>(tanPi(v.fh / fo));
        out[ChLogFh] = static_cast<float>(std::clamp(wantedHp, -40.0, 40.0) - logFo);
        out[ChHpfDamp] = static_cast<float>(1.0 / highpassQ(value(lp::hpfReso)));
    }

    // ---- Amplifier ----
    {
        const double contour = gateMode ? v.gate : std::max(0.0, v.sources[SrcEnv2]);
        v.contour = contour;
        const auto env2 = v.env[1].segment;
        const bool over = !v.keyDown
                          && (gateMode || env2 == Envelope::Segment::Release || env2 == Envelope::Segment::Idle)
                          && contour < freeThreshold;
        v.quietSteps = over ? v.quietSteps + 1 : 0;

        double gain = contour * value(lp::ampLevel) * v.unisonGain;
        gain *= 1.0 - value(lp::ampVelAmt) * (1.0 - now[SrcVelocity]);
        gain *= 1.0 - d.ampLfoDepth * (1.0 - tremolo) / 2.0;
        const double keyLevel = value(lp::kbdLevelLow) * low + value(lp::kbdLevelHigh) * high;
        if (keyLevel != 0)
            gain *= std::pow(10.0, 12.0 * keyLevel / 20.0);
        gain *= 1.0 - 0.75 * value(lp::pressLevel) * (1.0 - pressureNow);
        gain *= std::clamp(1.0 + sumOf(DstAmp), 0.0, 2.0);
        gain *= std::max(0.0, 1.0 + 0.035 * variation * v.levelDeviation);
        if (v.fading)
        {
            v.fadeOut = std::max(0.0, v.fadeOut - dt / 0.01);
            gain *= v.fadeOut;
        }
        if (over)
            gain = 0; // the last control step before the voice is free runs down to zero
        gain *= 0.25 * coreFade;

        const auto j = static_cast<int>(&v - voices.data());
        const double side = (j % 2 == 1 ? 1.0 : -1.0) * (j / 2 + 1) / 8.0;
        const double pan =
            std::clamp(value(lp::ampPan) + value(lp::ampSpread) * side + sumOf(DstPan), -1.0, 1.0);
        out[ChLeft] = static_cast<float>(gain * std::cos((pan + 1.0) * pi / 4.0));
        out[ChRight] = static_cast<float>(gain * std::sin((pan + 1.0) * pi / 4.0));
        out[ChSine] = static_cast<float>(postSineLevel * value(lp::ampSine));
    }
}

/** Moves the core-change fade by one control step (R-E9). Returns true when the core was switched. */
bool Layer::filterFades()
{
    const int style = choice(lp::fltStyle);
    const auto wanted = derived.filter;
    bool switched = false;
    if (wanted.core == activeFilter.core && !coreChanging)
    {
        activeStyle = style;
        activeFilter = wanted;
    }
    else if (numSounding() == 0)
    {
        activeStyle = style;
        activeFilter = wanted;
        coreFade = 1;
        coreChanging = false;
        return false;
    }
    else
        coreChanging = true;

    if (coreChanging && coreFade <= 0)
    {
        activeStyle = style;
        activeFilter = wanted;
        coreChanging = false;
        switched = true;
        for (auto& v : voices)
            v.dsp.clearCore();
    }
    coreFade = std::clamp(coreFade + (coreChanging ? -dt : dt) / coreFadeSeconds, 0.0, 1.0);
    if (coreFade < 1.0e-9)
        coreFade = 0;
    return switched;
}

void Layer::setUpKernel(const Channels* starts, const Channels* ends, int count)
{
    const auto used = [&](int channel)
    {
        for (int i = 0; i < count; ++i)
            if (starts[i][static_cast<size_t>(channel)] != 0 || ends[i][static_cast<size_t>(channel)] != 0)
                return true;
        return false;
    };
    const double fo = os * fs;
    kernel.xmodSource = choice(lp::xmodSrc) == 0 ? 1 : 2;
    kernel.xmodLinear = on(lp::xmodLin);
    kernel.xmodPitch[0] = on(lp::xmodToOsc1);
    kernel.xmodPitch[1] = on(lp::xmodToOsc2) && kernel.xmodSource == 2;
    kernel.xmodWidth[0] = on(lp::xmodToPw1);
    kernel.xmodWidth[1] = on(lp::xmodToPw2) && kernel.xmodSource == 2;
    kernel.xmodFilter = on(lp::xmodToFlt);
    kernel.xmodOn = used(ChXmod)
                    && (kernel.xmodPitch[0] || kernel.xmodPitch[1] || kernel.xmodWidth[0] || kernel.xmodWidth[1]
                        || kernel.xmodFilter);
    if (!kernel.xmodOn)
        kernel.xmodPitch[0] = kernel.xmodPitch[1] = kernel.xmodWidth[0] = kernel.xmodWidth[1] = kernel.xmodFilter =
            false;
    kernel.subOn = used(ChSub) || computeEverything;
    kernel.noiseOn = !noiseOff && (used(ChNoise) || computeEverything);
    kernel.sineOn = used(ChSine) || computeEverything;
    const bool slave = used(ChLevel2) || (kernel.xmodOn && kernel.xmodSource == 1) || computeEverything;
    kernel.oscOn[1] = slave;
    kernel.oscOn[2] = used(ChLevel3) || (kernel.xmodOn && kernel.xmodSource == 2) || computeEverything;
    kernel.oscOn[0] =
        used(ChLevel1) || kernel.subOn || kernel.sineOn || (kernel.sync && slave) || computeEverything;

    for (int o = 0; o < 3; ++o)
        kernel.tracking[o] = static_cast<float>(
            variation * oscStyle(choice(lp::osc(o, lp::OscStyle))).tauUs * 1.0e-6 * fo / twoTo32);

    const bool slope12 = choice(lp::hpfMode) == 1;
    kernel.linkXmod = on(lp::hpfLink);
    using Highpass = KernelParams::Highpass;
    // Bypassed at the bottom of its range, unless something moves it (R-E8).
    kernel.highpass = slope12 ? Highpass::slope12
                              : (value(lp::hpfCutoff) <= paramInfo(lp::hpfCutoff).a && !kernel.linkXmod
                                         && !derived.dstUsed[DstHpf]
                                     ? Highpass::bypass
                                     : Highpass::slope6);

    const auto& data = filterStyle(activeStyle);
    kernel.core = activeFilter.core;
    kernel.threeSections = activeFilter.threeSections;
    kernel.vs = static_cast<float>(
        static_cast<Style>(activeStyle) == Style::OB && activeFilter.core == FilterCore::Svf ? 2.0 : data.vs);
    kernel.vf = static_cast<float>(data.vf);
    kernel.compensation = static_cast<float>(data.c);
    kernel.averaged = data.averaged;
    kernel.mixerLimit = static_cast<float>(data.mixerLimit);
    kernel.ampVs = static_cast<float>(data.ampVs);
    kernel.ampPeak = static_cast<float>(data.ampPeak);
    kernel.biasS = static_cast<float>(data.biasS);
    kernel.biasF = static_cast<float>(data.biasF);
    kernel.clip = static_cast<float>(data.clip);
    kernel.svfMode = activeFilter.mode;
    const auto& weights = modeWeights(activeStyle, activeFilter.mode);
    for (size_t i = 0; i < weights.size(); ++i)
        kernel.weights[i] = static_cast<float>(weights[i]);
    const double tune =
        filterTune(activeStyle, activeFilter,
                   filterResonance(activeStyle, activeFilter.core, clamp01(value(lp::fltReso))));
    kernel.logFcMax =
        static_cast<float>(std::log2(std::min(std::min(0.45 * fo, fcHighest) * tune, data.highest * fo) / fFilter));
}

void Layer::render(float* out, const StepClock& clock)
{
    for (auto& v : voices)
        if (v.active && (v.quietSteps > 0 || (v.fading && v.fadeOut <= 0)))
            freeVoice(v);

    if (dirty)
        refreshDerived();
    dirty = false;
    variation = clamp01(value(lp::voiceVariation) / 100.0 + 0.5 * patch(pp::macro(6)));

    if (lastVoice >= 0 && !voices[static_cast<size_t>(lastVoice)].active)
        sumMatrix(voices[static_cast<size_t>(lastVoice)]);
    for (auto& v : voices)
        if (v.active)
            sumMatrix(v);

    advanceLayerModulators(clock);
    advanceMasters();
    const bool coreSwitched = filterFades();

    int active[numVoices] {};
    int count = 0;
    for (int j = 0; j < numVoices; ++j)
        if (voices[static_cast<size_t>(j)].active)
            active[count++] = j;

    const int n = kernel.numSamples;
    if (count > 0)
    {
        std::array<Channels, numVoices> starts, ends;
        for (int i = 0; i < count; ++i)
        {
            auto& v = voices[static_cast<size_t>(active[i])];
            const auto at = static_cast<size_t>(i);
            advanceVoice(v, clock, ends[at]);
            starts[at] = v.last;
            if (v.snap)
            {
                starts[at] = ends[at];
                starts[at][ChLeft] = starts[at][ChRight] = 0; // a free voice starts from silence
                v.snap = false;
            }
            if (coreSwitched)
                for (const auto c : { ChG, ChLogFc, ChRes })
                    starts[at][c] = ends[at][c];
            v.last = ends[at];
        }
        setUpKernel(starts.data(), ends.data(), count);

        std::memset(bus, 0, sizeof(float) * 2 * static_cast<size_t>(n));
        VoiceDsp spare[KernelGroup::capacity];
        Channels zero {};
        zero[ChHpfDamp] = 1;
        zero[ChLogFc] = zero[ChLogFh] = -20; // a low cutoff, so that an empty lane asks for nothing special
        for (int first = 0, size = 4; first < count; first += size)
        {
            KernelGroup group;
            group.size = size = groupSize != 0 ? groupSize : (count - first > 4 ? widestGroup() : 4);
            for (int l = 0; l < size; ++l)
            {
                if (first + l < count)
                {
                    const int j = active[first + l];
                    group.voice[l] = &voices[static_cast<size_t>(j)].dsp;
                    group.start[l] = &starts[static_cast<size_t>(first + l)];
                    group.end[l] = &ends[static_cast<size_t>(first + l)];
                    group.probe[l] = probes[static_cast<size_t>(j)];
                    group.anyProbe = group.anyProbe || group.probe[l] != nullptr;
                }
                else
                {
                    group.voice[l] = &spare[l];
                    group.start[l] = group.end[l] = &zero;
                }
            }
            renderGroup(kernel, group, bus);
        }
        decimatorQuiet = 0;
    }
    else
    {
        decimatorQuiet = std::min(decimatorQuiet + step, 1 << 20);
    }

    EffectParams p;
    p.j6HighpassStep = choice(lp::hpfJ6Step);
    const double macro8 = patch(pp::macro(7));
    p.ringOn = on(lp::ringOn);
    p.ringDepth = value(lp::ringDepth);
    p.ringSpeed = value(lp::ringSpeed);
    p.ringEnvDepth = value(lp::ringEnvDepth);
    p.ringAttack = value(lp::ringAttack);
    p.ringDecay = value(lp::ringDecay);
    p.resOn = on(lp::resOn);
    p.resMix = value(lp::resMix);
    p.resF[0] = value(lp::resF1);
    p.resF[1] = value(lp::resF2);
    p.resF[2] = value(lp::resF3);
    p.resRate = value(lp::resRate);
    p.resDepth = value(lp::resDepth);
    for (int k = 0; k < 2; ++k)
    {
        p.fxType[k] = choice(lp::fx(k, lp::FxType));
        p.fxSpeed[k] = value(lp::fx(k, lp::FxSpeed));
        p.fxDepth[k] = value(lp::fx(k, lp::FxDepth));
        p.fxMix[k] = clamp01(value(lp::fx(k, lp::FxMix)) + macro8);
        p.fxTogether[k] = choice(lp::fxJ6Motion(k)) == 1;
        p.fxMono[k] = choice(lp::fxP6Output(k)) == 1;
    }
    p.dlyOn = on(lp::dlyOn);
    p.dlySeconds = delaySeconds(on(lp::dlySync), targetValue(lp::dlyTime), choice(lp::dlyNote), choice(lp::dlyFeel),
                                clock.bpm);
    p.dlyFeedback = value(lp::dlyFeedback) / 100.0;
    p.dlyDecay = value(lp::dlyDecay);
    p.dlyMix = clamp01(value(lp::dlyMix) + macro8);
    p.level = value(lp::layerLevel);
    p.pan = value(lp::layerPan);

    if (count == 0 && effects.hasSourceTail())
        decimatorQuiet = 0;
    const bool silent = decimatorQuiet > Decimator::tail + step;
    if (silent)
        std::memset(out, 0, sizeof(float) * 2 * static_cast<size_t>(step));
    else
    {
        if (count == 0)
            std::memset(bus, 0, sizeof(float) * 2 * static_cast<size_t>(n));
        effects.processSource(bus, n, p);
        decimator.process(bus, out, step, os);
    }
    effects.process(out, step, p, silent);
}

} // namespace polysub
