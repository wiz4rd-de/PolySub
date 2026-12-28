#pragma once

// The plugin around the engine library: host parameters, buses, MIDI, state. Everything that is not
// needed on the audio thread is in the Session.

#include "Engine.h"
#include "HostParameters.h"
#include "Mailbox.h"
#include "Upgrade.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <tmpl/Realtime.h>
#include <tmpl/StateVersioning.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

class Session;

class PolySubAudioProcessor final : public juce::AudioProcessor
{
public:
    /** Version of the stored state format, see docs/FIXED_DECISIONS.md. */
    static constexpr int stateVersion = polysub::formatVersion;

    PolySubAudioProcessor();
    ~PolySubAudioProcessor() override;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    void processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    using AudioProcessor::processBlock;
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return JucePlugin_WantsMidiInput != 0; }
    bool producesMidi() const override { return JucePlugin_ProducesMidiOutput != 0; }
    bool isMidiEffect() const override { return JucePlugin_IsMidiEffect != 0; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return apvts; }
    ParameterStore& parameters() noexcept { return store; }
    HostParameter& parameter(int index) { return *hostParameters[static_cast<size_t>(index)]; }
    Session& session() noexcept { return *sessionPart; }

    // ---- To the audio thread, without locks for it --------------------------------------------------------------
    /** Loads a sound as in F-2. */
    void postPatch(const polysub::EnginePatch& patch) { patches.post(patch, ++postCount); }
    void postChords(const std::array<polysub::Chord, 2>& chords) { chordBlocks.post(chords, ++postCount); }
    void postSettings(const polysub::EngineSettings& settings);
    /** Notes, bend and wheel of the on-screen keyboard. Message thread only. */
    bool postKeyboard(polysub::Event::Kind kind, int a, int b = 0);
    std::atomic<bool> holdButton { false };
    std::atomic<bool> learningController { false }; ///< controllers go to the session instead of the engine
    std::atomic<bool> learningChord { false };      ///< the same for new notes

    // ---- From the audio thread -----------------------------------------------------------------------------------
    struct MidiReport
    {
        enum class Kind : std::uint8_t
        {
            Controller,
            NoteOn,
            NoteOff,
            ProgramChange
        };
        Kind kind {};
        int a = 0;
    };
    bool popReport(MidiReport& r) { return reports.pop(r); }

    /** What the meters and the keyboard show (R-U5). */
    struct Monitor
    {
        std::atomic<int> voices { 0 };
        std::atomic<float> load { 0 };                       ///< 0..1 of the available time, averaged over 1 s
        std::atomic<std::uint32_t> midiCount { 0 };
        std::array<std::atomic<float>, 2> peak {};           ///< the reader sets them back to 0
        std::atomic<bool> limited { false };                 ///< the limiter has worked; the reader sets it back
        std::array<std::atomic<std::uint64_t>, 2> keys {};   ///< pressed or played by the arpeggiator
        std::array<std::atomic<std::uint64_t>, 2> arpKeys {}; ///< the arpeggiator's list
        std::atomic<int> arpNote { -1 };                     ///< sounding note of the arpeggiator
        std::atomic<int> arpStep { -1 };                     ///< its place in the pattern
        std::atomic<bool> hasHostTempo { false };
        std::atomic<double> tempo { 120 };
        std::array<std::atomic<std::int8_t>, 128> controllers {}; ///< last received values, -1: none
    };
    Monitor monitor;

    /** Test interface: only while no audio runs. */
    polysub::Engine& engineForTests() noexcept { return *engine; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout
    createParameterLayout(ParameterStore& store, std::vector<HostParameter*>& pointers);

    void takeMail();
    int collectEvents(const juce::MidiBuffer& midi);
    void add(const polysub::Event& e);
    void addMidi(const std::uint8_t* bytes, int size, int offset);
    polysub::Transport readTransport() const;
    void publish(const juce::AudioBuffer<float>& buffer, juce::int64 startTicks);

    ParameterStore store;
    std::vector<HostParameter*> hostParameters;
    juce::AudioProcessorValueTreeState apvts;
    std::unique_ptr<polysub::Engine> engine;

    Mailbox<polysub::EnginePatch> patches;
    Mailbox<std::array<polysub::Chord, 2>> chordBlocks;
    Mailbox<polysub::EngineSettings> settingsBlocks;
    std::atomic<std::uint32_t> postCount { 0 };
    std::atomic<int> oversampling { 2 };

    polysub::EngineSettings settings; ///< audio thread
    tmpl::SpscQueue<polysub::Event, 512> keyboard;
    tmpl::SpscQueue<MidiReport, 1024> reports;
    static constexpr int maxEvents = 8192;
    std::vector<polysub::Event> events;
    int numEvents = 0;
    bool lastHold = false;

    juce::int64 busyTicks = 0;
    int measuredSamples = 0;

    std::unique_ptr<Session> sessionPart;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PolySubAudioProcessor)
};
