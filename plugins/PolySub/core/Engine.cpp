#include "Engine.h"

#include <cstring>

namespace polysub
{

bool isReservedController(int number)
{
    return number == 0 || number == 1 || number == 4 || number == 11 || number == 32 || number == 64 || number >= 120;
}

EnginePatch EnginePatch::init()
{
    EnginePatch p;
    for (int i = 0; i < numParams; ++i)
        p.positions[static_cast<size_t>(i)] = paramInfo(i).defaultPosition;
    return p;
}

std::array<std::int16_t, 128> EngineSettings::defaultCcMap()
{
    std::array<std::int16_t, 128> map;
    map.fill(-1);
    const auto set = [&map](size_t number, int param) { map[number] = static_cast<std::int16_t>(param); };
    set(7, patchParam(pp::volume));
    set(74, layerParam(0, lp::fltCutoff));
    set(71, layerParam(0, lp::fltReso));
    set(73, layerParam(0, lp::env(1, lp::EnvAttack)));
    set(72, layerParam(0, lp::env(1, lp::EnvRelease)));
    set(5, layerParam(0, lp::glideTime));
    set(93, layerParam(0, lp::fx(0, lp::FxMix)));
    set(94, layerParam(0, lp::dlyMix));
    return map;
}

// ================================================================================================
// Preparation, settings, patches
// ================================================================================================

Engine::Engine()
{
    incoming = EnginePatch::init();
    ccLast.fill(-1);
    loading = true;
    loadFade = 0;
}

void Engine::prepare(double sampleRate, const EngineSettings& newSettings)
{
    settings = newSettings;
    fs = sampleRate;
    step = stepSize(fs);
    dt = step / fs;
    smoothing = 1.0 - std::exp(-dt / 0.005);

    if (loading)
    {
        positions = incoming.positions;
        layers[0].chord = incoming.chords[0];
        layers[1].chord = incoming.chords[1];
        loading = false;
    }
    for (int i = 0; i < numQueued; ++i)
        positions[static_cast<size_t>(queued[static_cast<size_t>(i)])] =
            queuedPosition[static_cast<size_t>(queued[static_cast<size_t>(i)])];
    numQueued = 0;
    isQueued.reset();
    numMoving = 0;
    isMoving.reset();
    for (int i = 0; i < numParams; ++i)
    {
        const auto k = static_cast<size_t>(i);
        params.now[k] = params.target[k] = paramInfo(i).valueAt(positions[k]);
    }

    for (int l = 0; l < numLayers; ++l)
    {
        auto& layer = layers[static_cast<size_t>(l)];
        layer.prepare(l, fs, step, settings.oversampling, params);
        layer.masterTune = settings.masterTune;
    }
    arp.prepare();
    keys.fill({});
    pressed.fill(0);
    pedal.fill(false);
    holdButton = false;
    keyMode = patchChoice(pp::keyMode);
    layerBFade = keyMode != 0 ? 1 : 0;
    numPending = 0;
    loadFade = 1;
    bypassed = false;
    blockStart = 0;
    wasPlaying = false;
    clock = {};
    gainsPrimed = false;
    limiter.prepare(fs);
    available = 0;
    outboxSize = 0;
    ccLast.fill(-1);
    ccEngaged.fill(false);
}

void Engine::setSettings(const EngineSettings& s)
{
    const bool oversamplingChanged = s.oversampling != settings.oversampling;
    for (size_t i = 0; i < s.ccMap.size(); ++i)
        if (s.ccMap[i] != settings.ccMap[i])
            ccEngaged[i] = false;
    settings = s;
    for (auto& layer : layers)
    {
        layer.masterTune = s.masterTune;
        if (oversamplingChanged)
            layer.setOversampling(s.oversampling);
    }
    if (oversamplingChanged)
        clearAllKeys();
}

void Engine::setChord(int layer, const Chord& chord)
{
    if (loading) // the old sound still fades
        incoming.chords[static_cast<size_t>(layer)] = chord;
    else
        layers[static_cast<size_t>(layer)].chord = chord;
}

void Engine::loadPatch(const EnginePatch& patch)
{
    incoming = patch;
    for (int i = 0; i < numParams; ++i)
        incoming.positions[static_cast<size_t>(i)] = paramInfo(i).hosted(patch.positions[static_cast<size_t>(i)]);
    loading = true;
    // Changes that were waiting belong to the old sound.
    numQueued = 0;
    isQueued.reset();
}

void Engine::applyPatch()
{
    silenceAll();
    clearAllKeys();
    arp.prepare();
    pedal.fill(false);
    if (holdButton)
        notify(Notification::Kind::HoldCleared, 0, 0);
    holdButton = false;
    updateHold();

    positions = incoming.positions;
    numMoving = 0;
    isMoving.reset();
    for (int i = 0; i < numParams; ++i)
    {
        const auto k = static_cast<size_t>(i);
        params.now[k] = params.target[k] = paramInfo(i).valueAt(positions[k]);
    }
    for (int l = 0; l < numLayers; ++l)
    {
        auto& layer = layers[static_cast<size_t>(l)];
        layer.chord = incoming.chords[static_cast<size_t>(l)];
        layer.onParamChange(lp::voiceMono);
        layer.onParamChange(lp::voiceCount);
    }
    ccEngaged.fill(false);
    keyMode = patchChoice(pp::keyMode);
    layerBFade = keyMode != 0 ? 1 : 0;
    gainsPrimed = false;
    loading = false;
    loadFade = 1;
}

void Engine::silenceAll()
{
    for (auto& layer : layers)
        layer.silence();
}

void Engine::clearAllKeys()
{
    keys.fill({});
    pressed.fill(0);
    arp.clear();
    arp.takeCurrent();
    for (auto& layer : layers)
        layer.clearKeys();
}

// ================================================================================================
// Parameters
// ================================================================================================

void Engine::setParameter(int index, double position)
{
    const auto k = static_cast<size_t>(index);
    queuedPosition[k] = position;
    if (!isQueued[k])
    {
        isQueued[k] = true;
        queued[static_cast<size_t>(numQueued++)] = static_cast<std::int16_t>(index);
    }
}

void Engine::applyParameter(int index, double position, bool byController)
{
    const auto k = static_cast<size_t>(index);
    const auto& info = paramInfo(index);
    position = info.hosted(position);
    if (position == positions[k])
        return;
    positions[k] = position;
    params.target[k] = info.valueAt(position);
    if (!byController)
        for (size_t c = 0; c < settings.ccMap.size(); ++c)
            if (settings.ccMap[c] == index)
                ccEngaged[c] = false;

    if (info.smoothed)
    {
        if (!isMoving[k])
        {
            isMoving[k] = true;
            moving[static_cast<size_t>(numMoving++)] = static_cast<std::int16_t>(index);
        }
        return;
    }
    if (params.now[k] == params.target[k])
        return;
    params.now[k] = params.target[k];
    afterParameter(index);
}

void Engine::afterParameter(int index)
{
    if (const int l = layerOf(index); l < numLayers)
    {
        layers[static_cast<size_t>(l)].onParamChange(localOf(index));
        return;
    }
    switch (localOf(index))
    {
        case pp::keyMode:
            keyMode = patchChoice(pp::keyMode);
            for (auto& layer : layers)
                layer.fadeAllVoices();
            keys.fill({});
            pressed.fill(0);
            arp.clear();
            arp.takeCurrent();
            if (keyMode != 0)
                layerBFade = 1;
            break;
        case pp::arpOn:
        case pp::arpTarget: syncArp(); break;
        case pp::arpLatch:
            if (patch(pp::arpLatch) == 0)
                for (int key = 0; key < 128; ++key)
                    if (!keys[static_cast<size_t>(key)].down)
                        arp.remove(key);
            break;
        default: break;
    }
}

void Engine::smoothParameters()
{
    int kept = 0;
    for (int i = 0; i < numMoving; ++i)
    {
        const auto index = moving[static_cast<size_t>(i)];
        const auto k = static_cast<size_t>(index);
        const double target = params.target[k];
        double& now = params.now[k];
        now += (target - now) * smoothing;
        if (std::abs(target - now) <= 1.0e-6 * std::max(1.0e-3, std::abs(target)))
        {
            now = target;
            isMoving[k] = false;
        }
        else
            moving[static_cast<size_t>(kept++)] = index;
        if (const int l = layerOf(index); l < numLayers)
            layers[static_cast<size_t>(l)].markDirty();
    }
    numMoving = kept;
}

// ================================================================================================
// Keys (R-E15, R-E17, R-A1)
// ================================================================================================

bool Engine::channelMatches(int layer, int channel) const
{
    const auto wanted =
        static_cast<int>(params.now[static_cast<size_t>(layerParam(layer, lp::layerChannel))]);
    return channel == 0 || wanted == 0 || wanted == channel;
}

int Engine::layersFor(int key, int channel) const
{
    int mask = 1;
    if (keyMode == 1)
        mask = 3;
    else if (keyMode == 2)
        mask = key >= patchChoice(pp::split) ? 1 : 2;
    for (int l = 0; l < numLayers; ++l)
        if (!channelMatches(l, channel))
            mask &= ~(1 << l);
    return mask;
}

void Engine::noteOn(int key, int velocity, int channel)
{
    const int mask = layersFor(key, channel);
    if (mask == 0)
        return;
    const double vel = std::pow(velocity / 127.0, settings.velocityCurve == 0 ? 0.5 : settings.velocityCurve);
    auto& k = keys[static_cast<size_t>(key)];

    const int arpMask = patch(pp::arpOn) != 0 ? mask & (patchChoice(pp::arpTarget) + 1) : 0;
    if (arpMask != 0)
    {
        if (patch(pp::arpLatch) != 0)
        {
            bool otherHeld = false;
            for (int i = 0; i < 128; ++i)
                otherHeld = otherHeld || (i != key && keys[static_cast<size_t>(i)].down);
            if (!otherHeld)
                arp.clear();
        }
        arp.add(key, vel, arpMask);
    }
    k = { true, false, vel, mask, arpMask };
    pressed[static_cast<size_t>(key)] |= 1;
    for (int l = 0; l < numLayers; ++l)
        if ((mask & ~arpMask & (1 << l)) != 0)
            layers[static_cast<size_t>(l)].noteOn(key, vel);
}

void Engine::noteOff(int key, int velocity)
{
    auto& k = keys[static_cast<size_t>(key)];
    pressed[static_cast<size_t>(key)] &= static_cast<std::uint8_t>(~1u);
    for (auto& layer : layers)
        layer.noteOff(key, velocity / 127.0);
    if (!k.down)
        return;
    bool held = false;
    for (int l = 0; l < numLayers; ++l)
        held = held || ((k.layers & (1 << l)) != 0 && layers[static_cast<size_t>(l)].hasHold());
    if (held)
    {
        k.deferred = true;
        return;
    }
    k.down = false;
    if (patch(pp::arpLatch) == 0 || patch(pp::arpOn) == 0)
        arp.remove(key);
}

void Engine::updateHold()
{
    for (int l = 0; l < numLayers; ++l)
        layers[static_cast<size_t>(l)].setHold(pedal[static_cast<size_t>(l)], holdButton);
    for (int key = 0; key < 128; ++key)
    {
        auto& k = keys[static_cast<size_t>(key)];
        if (!k.deferred)
            continue;
        bool held = false;
        for (int l = 0; l < numLayers; ++l)
            held = held || ((k.layers & (1 << l)) != 0 && layers[static_cast<size_t>(l)].hasHold());
        if (held)
            continue;
        k.deferred = k.down = false;
        if (patch(pp::arpLatch) == 0 || patch(pp::arpOn) == 0)
            arp.remove(key);
    }
}

void Engine::setHoldButton(bool on)
{
    holdButton = on;
    updateHold();
}

/** The arpeggiator was switched, or plays other layers now. */
void Engine::syncArp()
{
    const int target = patch(pp::arpOn) != 0 ? patchChoice(pp::arpTarget) + 1 : 0;
    endArpNote(arp.takeCurrent());
    if (target == 0)
    {
        arp.clear();
        for (auto& k : keys)
            k.arpLayers = 0;
        return;
    }
    for (int key = 0; key < 128; ++key)
    {
        auto& k = keys[static_cast<size_t>(key)];
        if (!k.down)
        {
            if (arp.contains(key)) // latched
            {
                if ((k.layers & target) != 0)
                    arp.add(key, k.velocity, k.layers & target);
                else
                    arp.remove(key);
            }
            continue;
        }
        const int now = k.layers & target;
        for (int l = 0; l < numLayers; ++l)
            if ((now & ~k.arpLayers & (1 << l)) != 0)
                layers[static_cast<size_t>(l)].noteOff(key, 0.5, true);
        k.arpLayers = now;
        if (now != 0)
            arp.add(key, k.velocity, now);
        else
            arp.remove(key);
    }
}

void Engine::endArpNote(const Arpeggiator::Note& note, int except)
{
    if (note.key < 0)
        return;
    if (note.key < 128 && except == 0)
        pressed[static_cast<size_t>(note.key)] &= static_cast<std::uint8_t>(~2u);
    for (int l = 0; l < numLayers; ++l)
        if ((note.layers & ~except & (1 << l)) != 0)
            layers[static_cast<size_t>(l)].noteOff(note.key, 0.5, true);
}

void Engine::runArp(double at)
{
    if (patch(pp::arpOn) == 0)
        return;
    Arpeggiator::Settings s;
    s.mode = patchChoice(pp::arpMode);
    s.range = patchChoice(pp::arpRange);
    s.gate = patch(pp::arpGate) / 100.0;
    if (patch(pp::arpSync) != 0)
    {
        s.stepSamples = stepQuarters() * 60.0 / clock.bpm * fs;
        s.stepQuarters = clock.running ? stepQuarters() : 0;
    }
    else
        s.stepSamples = fs / patch(pp::arpRate);

    const auto actions = arp.advance(at, clock.ppq, s);
    if (const auto& n = actions.start; n.key >= 0)
    {
        for (int l = 0; l < numLayers; ++l)
            if ((n.layers & (1 << l)) != 0)
                layers[static_cast<size_t>(l)].noteOn(n.key, n.velocity, true);
        if (n.key < 128)
            pressed[static_cast<size_t>(n.key)] |= 2;
    }
    endArpNote(actions.end, actions.isTied() ? actions.start.layers : 0);
}

void Engine::allNotesOff()
{
    clearAllKeys();
    pedal.fill(false);
    if (holdButton)
        notify(Notification::Kind::HoldCleared, 0, 0);
    holdButton = false;
    for (auto& layer : layers)
        layer.allNotesOff();
}

// ================================================================================================
// MIDI (R-C1 to R-C6)
// ================================================================================================

void Engine::notify(Notification::Kind kind, int a, double value)
{
    if (outboxSize < static_cast<int>(outbox.size()))
        outbox[static_cast<size_t>(outboxSize++)] = { kind, a, value };
}

void Engine::controller(int number, int value, int channel)
{
    const auto forLayers = [&](auto&& f)
    {
        for (int l = 0; l < numLayers; ++l)
            if (channelMatches(l, channel))
                f(layers[static_cast<size_t>(l)], l);
    };
    switch (number)
    {
        case 1: forLayers([value](Layer& l, int) { l.wheel = value / 127.0; }); return;
        case 4: forLayers([value](Layer& l, int) { l.pedal1 = value / 127.0; }); return;
        case 11: forLayers([value](Layer& l, int) { l.pedal2 = value / 127.0; }); return;
        case 64:
            forLayers([this, value](Layer&, int l) { pedal[static_cast<size_t>(l)] = value >= 64; });
            updateHold();
            return;
        case 120:
            silenceAll();
            clearAllKeys();
            return;
        case 121:
            for (auto& l : layers)
            {
                l.wheel = l.bend = l.pressure = l.pedal1 = l.pedal2 = 0;
                for (auto& v : l.voices)
                    v.polyPressure = -1;
            }
            pedal.fill(false);
            updateHold();
            return;
        case 123: allNotesOff(); return;
        default: break;
    }
    if (!isReservedController(number))
        mappedController(number, value);
}

void Engine::mappedController(int number, int value)
{
    const auto n = static_cast<size_t>(number);
    const int index = settings.ccMap[n];
    if (index < 0)
        return;
    const auto& info = paramInfo(index);
    double position = value / 127.0;
    if (info.law == Law::Switch)
        position = value >= 64 ? 1.0 : 0.0;
    else if (info.isDiscrete())
        position = info.positionOfIndex(std::min(info.numSteps() - 1, value * info.numSteps() / 128));

    const double last = ccLast[n];
    ccLast[n] = position;
    if (settings.softTakeover && !ccEngaged[n])
    {
        const double current = positions[static_cast<size_t>(index)];
        const bool passed = std::abs(position - current) < 1.0e-6 || (last >= 0 && (last - current) * (position - current) <= 0);
        if (!passed)
            return;
    }
    ccEngaged[n] = true;
    applyParameter(index, position, true);
    notify(Notification::Kind::ParameterByController, index, position);
}

void Engine::consume(const Event& e)
{
    using Kind = Event::Kind;
    if (bypassed && (e.kind == Kind::NoteOn || e.kind == Kind::NoteOff))
        return;
    switch (e.kind)
    {
        case Kind::NoteOn:
            if (e.b > 0)
                noteOn(e.a, e.b, e.channel);
            else
                noteOff(e.a, 64);
            break;
        case Kind::NoteOff: noteOff(e.a, e.b); break;
        case Kind::PitchBend:
        {
            const double bend = std::clamp((e.a - 8192) / 8191.0, -1.0, 1.0);
            for (int l = 0; l < numLayers; ++l)
                if (channelMatches(l, e.channel))
                    layers[static_cast<size_t>(l)].bend = bend;
            break;
        }
        case Kind::ChannelPressure:
            for (int l = 0; l < numLayers; ++l)
                if (channelMatches(l, e.channel))
                    layers[static_cast<size_t>(l)].pressure = e.a / 127.0;
            break;
        case Kind::PolyPressure:
            for (int l = 0; l < numLayers; ++l)
                if (channelMatches(l, e.channel))
                    layers[static_cast<size_t>(l)].polyPressure(e.a, e.b / 127.0);
            break;
        case Kind::Controller: controller(e.a, e.b, e.channel); break;
        case Kind::ProgramChange: notify(Notification::Kind::ProgramChange, e.a, 0); break;
        case Kind::Parameter: applyParameter(e.a, e.value, false); break;
    }
}

// ================================================================================================
// Audio
// ================================================================================================

int Engine::numSounding() const { return layers[0].numSounding() + layers[1].numSounding(); }

void Engine::startStep(double at)
{
    // `at` counts samples since prepare; the clock was set for this control step by process().
    smoothParameters();

    if (!bypassed)
        runArp(at);

    StepClock end = clock;
    end.ppq += step * clock.bpm / (60.0 * fs);

    const auto n = static_cast<size_t>(step);
    alignas(16) std::array<float, 128> layerAudio;
    std::memset(audio.data(), 0, sizeof(float) * 2 * n);

    const double b = patch(pp::balance);
    const double targets[2] = { keyMode == 0 ? 1.0 : std::min(1.0, 1.0 + b), keyMode == 0 ? 1.0 : std::min(1.0, 1.0 - b) };
    const auto volume = static_cast<float>(std::pow(10.0, patch(pp::volume) / 20.0));
    double fadeTarget = 1;
    if (loading)
        fadeTarget = std::max(0.0, loadFade - dt / loadFadeSeconds);
    const auto masterTarget = static_cast<float>(volume * fadeTarget);
    if (!gainsPrimed)
    {
        balance[0] = static_cast<float>(targets[0]);
        balance[1] = static_cast<float>(targets[1]);
        master = masterTarget;
        gainsPrimed = true;
    }

    for (int l = 0; l < numLayers; ++l)
    {
        auto& layer = layers[static_cast<size_t>(l)];
        double gain = targets[l];
        if (l == 1)
        {
            if (keyMode == 0) // after a change to Single, B fades and is then left out
            {
                if (layerBFade <= 0)
                    continue;
                layerBFade = std::max(0.0, layerBFade - dt / 0.01);
            }
            gain *= layerBFade;
        }
        layer.render(layerAudio.data(), end);
        float g = balance[l];
        const float move = (static_cast<float>(gain) - g) / static_cast<float>(step);
        for (size_t i = 0; i < n; ++i)
        {
            g += move;
            audio[2 * i] += g * layerAudio[2 * i];
            audio[2 * i + 1] += g * layerAudio[2 * i + 1];
        }
        balance[l] = static_cast<float>(gain);
        if (l == 1 && layerBFade <= 0)
        {
            layer.silence();
            balance[1] = 1;
        }
    }

    float m = master;
    const float move = (masterTarget - m) / static_cast<float>(step);
    for (size_t i = 0; i < n; ++i)
    {
        m += move;
        for (size_t c = 0; c < 2; ++c)
            audio[2 * i + c] *= m;
    }
    limiter.process(audio.data(), step);
    master = masterTarget;
    loadFade = fadeTarget;
    available = step;
}

void Engine::process(const Event* events, int numEvents, const Transport& transport, float* left, float* right, int n)
{
    const ScopedFlushDenormals flush;
    outboxSize = 0;
    bypassed = false;

    clock.bpm = transport.hasTempo && transport.bpm > 0 ? transport.bpm : patch(pp::tempo);
    clock.running = transport.playing;
    if (transport.playing)
    {
        // A jump of the host position ends the note of the arpeggiator (§8).
        const double tolerance = 1.0e-3 + 2.0 * clock.bpm / (60.0 * fs);
        if (!wasPlaying || std::abs(transport.ppq - expectedPpq) > tolerance)
        {
            endArpNote(arp.takeCurrent());
            arp.relock();
        }
        expectedPpq = transport.ppq + n * clock.bpm / (60.0 * fs);
    }
    wasPlaying = transport.playing;

    int nextEvent = 0;
    int done = 0;
    while (done < n)
    {
        if (available == 0)
        {
            const double at = blockStart + done;
            clock.bpm = transport.hasTempo && transport.bpm > 0 ? transport.bpm : patch(pp::tempo);
            clock.ppq = transport.ppq + done * clock.bpm / (60.0 * fs);

            if (loading && (loadFade <= 0 || (layers[0].isSilent() && (keyMode == 0 || layers[1].isSilent()))))
                applyPatch();
            if (!loading) // while the old sound fades, everything else waits
            {
                for (int i = 0; i < numQueued; ++i)
                {
                    const auto k = static_cast<size_t>(queued[static_cast<size_t>(i)]);
                    applyParameter(static_cast<int>(k), queuedPosition[k], false);
                }
                numQueued = 0;
                isQueued.reset();
                for (int i = 0; i < numPending; ++i)
                    consume(pending[static_cast<size_t>(i)]);
                numPending = 0;
                while (nextEvent < numEvents && events[nextEvent].offset <= done)
                    consume(events[nextEvent++]);
            }
            startStep(at);
        }
        const int count = std::min(available, n - done);
        const float* from = audio.data() + 2 * (step - available);
        for (int i = 0; i < count; ++i)
        {
            if (right != nullptr)
            {
                left[done + i] = from[2 * i];
                right[done + i] = from[2 * i + 1];
            }
            else
                left[done + i] = 0.5f * (from[2 * i] + from[2 * i + 1]);
        }
        available -= count;
        done += count;
    }
    for (; nextEvent < numEvents; ++nextEvent)
        if (numPending < maxPending)
            pending[static_cast<size_t>(numPending++)] = events[nextEvent];
    blockStart += n;
}

void Engine::processBypassed(const Event* events, int numEvents, float* left, float* right, int n)
{
    outboxSize = 0;
    if (!bypassed)
    {
        silenceAll();
        clearAllKeys();
        limiter.reset();
    }
    bypassed = true;
    if (loading)
        applyPatch();
    for (int i = 0; i < numQueued; ++i)
    {
        const auto k = static_cast<size_t>(queued[static_cast<size_t>(i)]);
        applyParameter(static_cast<int>(k), queuedPosition[k], false);
    }
    numQueued = 0;
    isQueued.reset();
    for (int i = 0; i < numPending; ++i)
        consume(pending[static_cast<size_t>(i)]);
    numPending = 0;
    for (int i = 0; i < numEvents; ++i)
        consume(events[i]);
    // Nothing sounds, so the values need no smoothing.
    for (int i = 0; i < numMoving; ++i)
    {
        const auto k = static_cast<size_t>(moving[static_cast<size_t>(i)]);
        params.now[k] = params.target[k];
        isMoving[k] = false;
    }
    numMoving = 0;
    for (auto& layer : layers)
        layer.markDirty();

    std::memset(left, 0, sizeof(float) * static_cast<size_t>(n));
    if (right != nullptr)
        std::memset(right, 0, sizeof(float) * static_cast<size_t>(n));
    // Keep the grid of the control steps.
    blockStart += n;
    available = (available - n) % step;
    if (available < 0)
        available += step;
    audio.fill(0);
    wasPlaying = false;
}

} // namespace polysub
