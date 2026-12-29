#include "PluginProcessor.h"

#include "DesktopScale.h"
#include "PluginEditor.h"
#include "Session.h"

#include <algorithm>

using polysub::Event;

PolySubAudioProcessor::PolySubAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true)),
      // The state type ("PolySub") is written into every saved state: never change it.
      apvts(*this, nullptr, "PolySub", createParameterLayout(store, hostParameters)),
      engine(std::make_unique<polysub::Engine>()),
      events(static_cast<size_t>(maxEvents))
{
    for (auto& c : monitor.controllers)
        c.store(-1);
    sessionPart = std::make_unique<Session>(*this);
    // The title bar, the menu and the dialogs of the program itself. Its window does not exist yet.
    if (wrapperType == wrapperType_Standalone)
        if (const double zoom = desktop::missingZoom(nullptr); !juce::approximatelyEqual(zoom, 1.0))
            juce::Desktop::getInstance().setGlobalScaleFactor(static_cast<float>(zoom));
}

PolySubAudioProcessor::~PolySubAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
PolySubAudioProcessor::createParameterLayout(ParameterStore& store, std::vector<HostParameter*>& pointers)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < polysub::numParams; ++i)
    {
        auto parameter = std::make_unique<HostParameter>(i, store);
        pointers.push_back(parameter.get());
        layout.add(std::move(parameter));
    }
    return layout;
}

bool PolySubAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (!layouts.inputBuses.isEmpty() || layouts.outputBuses.size() != 1)
        return false;
    const auto main = layouts.getMainOutputChannelSet();
    return main == juce::AudioChannelSet::stereo() || main == juce::AudioChannelSet::mono();
}

void PolySubAudioProcessor::postSettings(const polysub::EngineSettings& s)
{
    oversampling = s.oversampling;
    settingsBlocks.post(s);
    if (s.oversampling != 0)
        setLatencySamples(polysub::Engine::latency(s.oversampling, getSampleRate() > 0 ? getSampleRate() : 48000.0));
}

bool PolySubAudioProcessor::postKeyboard(Event::Kind kind, int a, int b)
{
    return keyboard.push({ .offset = 0, .kind = kind, .channel = 0, .a = a, .b = b, .value = 0 });
}

void PolySubAudioProcessor::prepareToPlay(double sampleRate, int)
{
    Event stale; // keys that were clicked while no audio ran
    while (keyboard.pop(stale))
    {
    }
    takeMail();
    engine->prepare(sampleRate, settings);
    setLatencySamples(engine->latency());
    lastHold = false;
    busyTicks = 0;
    measuredSamples = 0;
}

/** Everything that waits for the engine, in the order in which it was sent. */
void PolySubAudioProcessor::takeMail()
{
    if (const auto* s = settingsBlocks.take())
    {
        settings = *s;
        engine->setSettings(settings);
    }
    const auto* patch = patches.take();
    const auto* chords = chordBlocks.take();
    if (patch != nullptr)
        engine->loadPatch(*patch);
    if (chords != nullptr && (patch == nullptr || static_cast<std::int32_t>(chordBlocks.takenOrder() - patches.takenOrder()) > 0))
        for (int l = 0; l < polysub::numLayers; ++l)
            engine->setChord(l, (*chords)[static_cast<size_t>(l)]);
    store.forEngine.takeAll([this](int i) { engine->setParameter(i, store.position(i)); });
}

void PolySubAudioProcessor::add(const Event& e)
{
    if (numEvents < maxEvents)
        events[static_cast<size_t>(numEvents++)] = e;
}

void PolySubAudioProcessor::addMidi(const std::uint8_t* bytes, int size, int offset)
{
    using Kind = Event::Kind;
    if (size < 1)
        return;
    const int type = bytes[0] & 0xf0;
    const auto channel = static_cast<std::uint8_t>((bytes[0] & 0x0f) + 1);
    const int a = size > 1 ? bytes[1] & 0x7f : 0;
    const int b = size > 2 ? bytes[2] & 0x7f : 0;
    Event e { .offset = offset, .kind = Kind::NoteOn, .channel = channel, .a = a, .b = b, .value = 0 };
    switch (type)
    {
        case 0x80:
            e.kind = Kind::NoteOff;
            if (learningChord.load(std::memory_order_relaxed))
                reports.push({ MidiReport::Kind::NoteOff, a });
            break;
        case 0x90:
            if (learningChord.load(std::memory_order_relaxed))
            {
                reports.push({ b > 0 ? MidiReport::Kind::NoteOn : MidiReport::Kind::NoteOff, a });
                if (b > 0)
                    return;
            }
            break;
        case 0xa0: e.kind = Kind::PolyPressure; break;
        case 0xb0:
            e.kind = Kind::Controller;
            monitor.controllers[static_cast<size_t>(a)].store(static_cast<std::int8_t>(b), std::memory_order_relaxed);
            if (learningController.load(std::memory_order_relaxed))
            {
                reports.push({ MidiReport::Kind::Controller, a });
                if (!polysub::isReservedController(a))
                    return;
            }
            break;
        case 0xc0: e.kind = Kind::ProgramChange; break;
        case 0xd0: e.kind = Kind::ChannelPressure; break;
        case 0xe0:
            e.kind = Kind::PitchBend;
            e.a = a + 128 * b;
            break;
        default: return;
    }
    add(e);
}

int PolySubAudioProcessor::collectEvents(const juce::MidiBuffer& midi)
{
    numEvents = 0;
    Event e;
    while (keyboard.pop(e)) // without a time stamp: at the start of the block
        add(e);
    for (const auto m : midi)
    {
        monitor.midiCount.fetch_add(1, std::memory_order_relaxed);
        addMidi(m.data, m.numBytes, m.samplePosition);
    }
    return numEvents;
}

polysub::Transport PolySubAudioProcessor::readTransport() const
{
    polysub::Transport t;
    if (auto* head = getPlayHead())
        if (const auto position = head->getPosition())
        {
            if (const auto bpm = position->getBpm())
            {
                t.hasTempo = *bpm > 0;
                t.bpm = *bpm;
            }
            if (const auto ppq = position->getPpqPosition())
            {
                t.playing = position->getIsPlaying() && t.hasTempo;
                t.ppq = *ppq;
            }
        }
    return t;
}

void PolySubAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const auto start = juce::Time::getHighResolutionTicks();
    takeMail();
    if (const bool hold = holdButton.load(std::memory_order_relaxed); hold != lastHold)
        engine->setHoldButton(lastHold = hold);
    collectEvents(midi);
    midi.clear(); // R-C7
    const int channels = buffer.getNumChannels();
    if (channels == 0)
        return;
    const auto transport = readTransport();
    monitor.hasHostTempo.store(transport.hasTempo, std::memory_order_relaxed);
    engine->process(events.data(), numEvents, transport, buffer.getWritePointer(0),
                    channels > 1 ? buffer.getWritePointer(1) : nullptr, buffer.getNumSamples());
    publish(buffer, start);
}

void PolySubAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const auto start = juce::Time::getHighResolutionTicks();
    takeMail();
    collectEvents(midi);
    midi.clear();
    const int channels = buffer.getNumChannels();
    if (channels == 0)
        return;
    engine->processBypassed(events.data(), numEvents, buffer.getWritePointer(0),
                            channels > 1 ? buffer.getWritePointer(1) : nullptr, buffer.getNumSamples());
    publish(buffer, start);
}

/** The lock-free snapshot for the interface, and what the session has to know. */
void PolySubAudioProcessor::publish(const juce::AudioBuffer<float>& buffer, juce::int64 startTicks)
{
    using Kind = polysub::Notification::Kind;
    constexpr auto relaxed = std::memory_order_relaxed;
    for (int i = 0; i < engine->numNotifications(); ++i)
    {
        const auto& n = engine->notifications()[i];
        switch (n.kind)
        {
            case Kind::ParameterByController: store.setByEngine(n.a, n.value); break;
            case Kind::ProgramChange: reports.push({ MidiReport::Kind::ProgramChange, n.a }); break;
            case Kind::HoldCleared: holdButton.store(lastHold = false, relaxed); break;
        }
    }

    monitor.voices.store(engine->numSounding(), relaxed);
    monitor.tempo.store(engine->tempo(), relaxed);
    for (int c = 0; c < std::min(2, buffer.getNumChannels()); ++c)
    {
        auto& peak = monitor.peak[static_cast<size_t>(c)];
        if (const float now = buffer.getMagnitude(c, 0, buffer.getNumSamples()); now > peak.load(relaxed))
            peak.store(now, relaxed);
    }
    if (engine->takeLimiterGain() < 1.0f)
        monitor.limited.store(true, relaxed);
    if (buffer.getNumChannels() == 1)
        monitor.peak[1].store(monitor.peak[0].load(relaxed), relaxed);

    std::uint64_t keys[2] {}, listed[2] {};
    for (size_t k = 0; k < 128; ++k)
        if (engine->pressedKeys()[k] != 0)
            keys[k / 64] |= std::uint64_t { 1 } << (k % 64);
    const auto& arp = engine->arpeggiator();
    for (int i = 0; i < arp.size(); ++i)
        if (const auto k = static_cast<size_t>(arp.entry(i).key); k < 128)
            listed[k / 64] |= std::uint64_t { 1 } << (k % 64);
    for (size_t w = 0; w < 2; ++w)
    {
        monitor.keys[w].store(keys[w], relaxed);
        monitor.arpKeys[w].store(listed[w], relaxed);
    }
    monitor.arpNote.store(arp.soundingKey(), relaxed);
    monitor.arpStep.store(arp.patternStep(), relaxed);

    busyTicks += juce::Time::getHighResolutionTicks() - startTicks;
    measuredSamples += buffer.getNumSamples();
    if (const double fs = getSampleRate(); fs > 0 && measuredSamples >= fs)
    {
        const double busy = juce::Time::highResolutionTicksToSeconds(busyTicks);
        monitor.load.store(static_cast<float>(busy * fs / measuredSamples), relaxed);
        busyTicks = 0;
        measuredSamples = 0;
    }
}

void PolySubAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    sessionPart->writeToState(apvts);
    tmpl::saveVersionedState(apvts, stateVersion, destination);
}

namespace
{
/** The parameters in a tree of an older version. It holds the position of a continuous parameter and the index of a
    discrete one; a missing one has its default. */
class StoredPositions final : public polysub::PositionSource
{
public:
    explicit StoredPositions(const juce::ValueTree& tree) : state(tree) {}
    juce::ValueTree find(int index) const
    {
        return state.getChildWithProperty("id", juce::String(polysub::paramInfo(index).id));
    }
    double position(int index) const override
    {
        const auto& info = polysub::paramInfo(index);
        const auto parameter = find(index);
        if (!parameter.isValid())
            return info.defaultPosition;
        const double stored = parameter["value"];
        return info.isDiscrete() ? info.positionOfIndex(juce::jlimit(0, info.numSteps() - 1, juce::roundToInt(stored))) : stored;
    }
    /** For continuous parameters. */
    void set(int index, double position) const
    {
        if (auto parameter = find(index); parameter.isValid() && !juce::exactlyEqual(position, static_cast<double>(parameter["value"])))
            parameter.setProperty("value", position, nullptr);
    }

private:
    juce::ValueTree state;
};

/** Older versions have other ranges for some times and rates and another pulse-width modulation (Upgrade.h). */
void migrateState(juce::ValueTree& state, int fromVersion)
{
    const StoredPositions stored(state);
    if (fromVersion == 1)
        for (int i = 0; i < polysub::numFirstParams; ++i)
        {
            if (polysub::paramInfo(i).isDiscrete())
                continue;
            const int law = polysub::lawParam(i);
            stored.set(i, polysub::positionFromVersion1(i, stored.position(i), law >= 0 ? stored.choice(law) : 0));
        }
    if (fromVersion < 3)
        polysub::upgradePulseWidths(stored, [&stored](int i, double x) { stored.set(i, x); });
}
} // namespace

void PolySubAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    {
        const ParameterStore::ScopedLoad load;
        if (tmpl::loadVersionedState(apvts, data, sizeInBytes, stateVersion, migrateState) == tmpl::StateLoadResult::invalidData)
            return;
    }
    sessionPart->readFromState(apvts);
}

juce::AudioProcessorEditor* PolySubAudioProcessor::createEditor()
{
    return new PolySubEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PolySubAudioProcessor();
}
