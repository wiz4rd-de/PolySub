#pragma once

// The sound engine without any host or file access (SPEC.md §7.1 to §7.4): events, tempo, parameter
// smoothing, patch loading, key modes, arpeggiator, the two layers and the output. All member functions
// are called from the audio thread, or while no audio runs.

#include "Arpeggiator.h"
#include "Layer.h"
#include "Limiter.h"

#include <array>
#include <bitset>
#include <cstdint>

namespace polysub
{

struct Event
{
    enum class Kind : std::uint8_t
    {
        NoteOn,          ///< a: key, b: velocity 1..127
        NoteOff,         ///< a: key, b: velocity 0..127
        PitchBend,       ///< a: 0..16383
        ChannelPressure, ///< a: 0..127
        PolyPressure,    ///< a: key, b: 0..127
        Controller,      ///< a: number, b: value
        ProgramChange,   ///< a: number
        Parameter        ///< a: parameter index, value: position
    };
    int offset = 0; ///< sample position inside the block
    Kind kind = Kind::NoteOn;
    std::uint8_t channel = 1; ///< 1..16, 0: from the on-screen keyboard, reaches every layer
    int a = 0, b = 0;
    double value = 0;
};

/** What the host tells about its transport, at the first sample of a block. */
struct Transport
{
    bool hasTempo = false;
    double bpm = 120;
    bool playing = false; ///< runs and gives a position
    double ppq = 0;
};

/** A complete sound as the engine needs it. */
struct EnginePatch
{
    std::array<double, static_cast<size_t>(numParams)> positions {};
    std::array<Chord, numLayers> chords {};
    static EnginePatch init(); ///< all defaults
};

/** §4.6, as far as the engine is concerned. */
struct EngineSettings
{
    double masterTune = 0;
    int oversampling = 2;
    int velocityCurve = 1; ///< Soft, Linear, Hard
    bool softTakeover = false;
    std::array<std::int16_t, 128> ccMap = defaultCcMap(); ///< parameter index or -1
    static std::array<std::int16_t, 128> defaultCcMap();
};

/** R-C1: controllers with a fixed function. */
bool isReservedController(int number);

/** Something the rest of the plugin has to know, collected per block. */
struct Notification
{
    enum class Kind : std::uint8_t
    {
        ParameterByController, ///< a: parameter, value: position
        ProgramChange,         ///< a: number
        HoldCleared
    };
    Kind kind {};
    int a = 0;
    double value = 0;
};

class Engine
{
public:
    Engine();

    void prepare(double sampleRate, const EngineSettings& settings);
    /** Host samples per control step at a sample rate (R-E1). */
    static int stepSize(double sampleRate) { return sampleRate <= 50000 ? 16 : (sampleRate <= 100000 ? 32 : 64); }
    /** Delay in host samples: the decimator and the limiter (R-E1). */
    static int latency(int oversampling, double sampleRate)
    {
        return Decimator::latency(oversampling) + Limiter::latency(sampleRate);
    }
    int latency() const { return latency(settings.oversampling, fs); }

    /** Applies settings at once; a new oversampling factor frees all voices. */
    void setSettings(const EngineSettings& newSettings);
    void setChord(int layer, const Chord& chord);
    /** Loads a patch as in F-2: fade, all voices free, lines clear, then the new values. */
    void loadPatch(const EnginePatch& patch);
    /** Takes effect at the next control step. */
    void setParameter(int index, double position);
    void setHoldButton(bool on);

    /** `right` may be null for a mono bus. Events are sorted by offset. */
    void process(const Event* events, int numEvents, const Transport& transport, float* left, float* right, int n);
    /** Host bypass: silence, but parameters keep working. */
    void processBypassed(const Event* events, int numEvents, float* left, float* right, int n);

    const Notification* notifications() const { return outbox.data(); }
    int numNotifications() const { return outboxSize; }

    // ---- Read by the interface and the tests -----------------------------------------------------------------
    const ParamValues& values() const { return params; }
    double position(int index) const { return positions[static_cast<size_t>(index)]; }
    const Layer& layer(int i) const { return layers[static_cast<size_t>(i)]; }
    Layer& layerForTests(int i) { return layers[static_cast<size_t>(i)]; }
    const Arpeggiator& arpeggiator() const { return arp; }
    bool isLayerPlayed(int i) const { return i == 0 || keyMode != 0; }
    int numSounding() const;
    /** The lowest gain of the limiter since the last call, 1 when it had nothing to do. */
    float takeLimiterGain() { return limiter.takeLowestGain(); }
    double tempo() const { return clock.bpm; }
    bool isLoading() const { return loading; }
    /** Keys that sound because of MIDI, the on-screen keyboard or the arpeggiator. */
    const std::array<std::uint8_t, 128>& pressedKeys() const { return pressed; }

    static constexpr double loadFadeSeconds = 0.008;

private:
    struct PlayerKey
    {
        bool down = false;     ///< held, or its key-up is deferred by hold
        bool deferred = false;
        double velocity = 0;
        int layers = 0;    ///< layers in whose range the key is
        int arpLayers = 0; ///< those that the arpeggiator plays
    };

    void startStep(double at);
    void consume(const Event& e);
    void applyPatch();
    void applyParameter(int index, double position, bool byController);
    void afterParameter(int index);
    void smoothParameters();

    int layersFor(int key, int channel) const;
    bool channelMatches(int layer, int channel) const;
    void noteOn(int key, int velocity, int channel);
    void noteOff(int key, int velocity);
    void controller(int number, int value, int channel);
    void mappedController(int number, int value);
    void updateHold();
    void syncArp();
    void runArp(double at);
    void endArpNote(const Arpeggiator::Note& note, int except = 0);
    void clearAllKeys();
    void silenceAll();
    void allNotesOff();
    void notify(Notification::Kind kind, int a, double value);
    double stepQuarters() const { return divisionQuarters[static_cast<int>(patch(pp::arpDiv))]; }
    double patch(int local) const { return params.now[static_cast<size_t>(patchParam(local))]; }
    int patchChoice(int local) const { return static_cast<int>(patch(local)); }

    EngineSettings settings;
    double fs = 48000;
    int step = 16;
    double dt = 16.0 / 48000.0;

    ParamValues params;
    std::array<double, static_cast<size_t>(numParams)> positions {};
    std::array<std::int16_t, static_cast<size_t>(numParams)> moving {}; ///< parameters that are being smoothed
    std::bitset<static_cast<size_t>(numParams)> isMoving;
    int numMoving = 0;
    double smoothing = 1;

    // Changes from the host interface, waiting for the next control step
    std::array<double, static_cast<size_t>(numParams)> queuedPosition {};
    std::array<std::int16_t, static_cast<size_t>(numParams)> queued {};
    std::bitset<static_cast<size_t>(numParams)> isQueued;
    int numQueued = 0;

    // Events after the last control step of a block
    static constexpr int maxPending = 4096;
    std::array<Event, maxPending> pending {};
    int numPending = 0;

    std::array<Layer, numLayers> layers;
    Arpeggiator arp;
    std::array<PlayerKey, 128> keys {};
    std::array<std::uint8_t, 128> pressed {};
    std::array<bool, numLayers> pedal {};
    bool holdButton = false;
    int keyMode = 0;
    double layerBFade = 0;

    EnginePatch incoming;
    bool loading = false;
    double loadFade = 1;
    bool bypassed = false;

    StepClock clock;
    double blockStart = 0;  ///< absolute sample position of the current block
    double expectedPpq = 0; ///< host position if nothing jumps
    bool wasPlaying = false;

    // Soft takeover (R-C3)
    std::array<double, 128> ccLast {};
    std::array<bool, 128> ccEngaged {};

    float balance[2] { 1, 1 };
    float master = 1;
    bool gainsPrimed = false;
    Limiter limiter;

    alignas(16) std::array<float, 128> audio {}; ///< one control step, interleaved
    int available = 0;

    std::array<Notification, 256> outbox {};
    int outboxSize = 0;
};

} // namespace polysub
