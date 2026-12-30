#pragma once

// One layer: 16 voices with their modulators, voice allocation, the modulation matrix and the effect
// chain (R-E3 to R-E18, R-M1 to R-M3). Used by Engine only; everything runs on the audio thread.

#include "Decimator.h"
#include "Effects.h"
#include "Modulators.h"
#include "VoiceKernel.h"

#include <array>
#include <cstdint>

namespace polysub
{

/** Current values of all parameters. Smoothed parameters hold their smoothed value. */
struct ParamValues
{
    std::array<double, static_cast<size_t>(numParams)> now {};    ///< smoothed value
    std::array<double, static_cast<size_t>(numParams)> target {}; ///< value of the last change
};

/** The chord of a layer (§4.4): ascending semitone offsets from the lowest note, always with 0. */
struct Chord
{
    std::array<std::int8_t, 8> offsets {};
    int size = 1;
    bool operator==(const Chord&) const = default;
};

/** Tempo and transport at one control step. */
struct StepClock
{
    double bpm = 120;
    bool running = false; ///< the host transport runs and gives a position
    double ppq = 0;       ///< position at the end of the control step
};

struct Voice
{
    // ---- Allocation ----
    bool active = false;  ///< false: free
    bool keyDown = false; ///< the key is held (or its key-up is deferred by hold)
    int key = -1;         ///< key that started the note
    int note = 60;        ///< sounding note: key plus chord offset
    int lastNote = -1;
    std::uint64_t startOrder = 0, freeOrder = 0;
    bool hasPlayed = false;
    int quietSteps = 0;     ///< control steps with a contour below the free threshold
    double fadeOut = 1;     ///< 10 ms fade of a key-mode change
    bool fading = false;
    bool damped = false;    ///< Envelope 2 releases in 20 ms
    double unisonCents = 0, unisonGain = 1;

    // ---- Performance ----
    double velocity = 0, releaseVelocity = 0;
    double polyPressure = -1; ///< -1 until a polyphonic pressure has arrived for the key

    // ---- Modulators ----
    Slew glide;
    double nk = 60; ///< key after glide
    Envelope env[numEnvs];
    Lfo lfo[numLfos];
    Ramp ramp[numRamps];
    Slew lag;
    double track[numTracks] {};
    double gate = 0;
    double driftFrom[3] {}, driftTo[3] {}, driftTime = 0;
    double drift[3] {};

    /** Source values of R-M1 of the last control step. */
    std::array<double, numSources> sources {};
    double tremolo = 0; ///< LFO 1 between -1 and +1 in every style (R-E10)
    std::array<double, 2> widening {}; ///< LFO 1 and 2 between 0 and their level, without the delay (R-E4)

    // ---- Fixed deviations of R-E20 ----
    double spread[3] {}, cutoffDeviation = 0, resonanceDeviation = 0, timeDeviation = 0, levelDeviation = 0;
    Random startPhases, driftRandom[3];

    // ---- Audio ----
    VoiceDsp dsp;
    Channels last {}; ///< channel values at the end of the last control step
    bool snap = true; ///< the next control step starts at its own values, without interpolation

    // ---- Read by the test interface ----
    double frequency[3] {}; ///< Hz
    double fc = 0, fh = 0, resonance = 0;
    double contour = 0;
    std::array<double, numDestinations> sums {};
};

class Layer
{
public:
    void prepare(int index, double sampleRate, int hostStep, int oversampling, const ParamValues& values);
    void setOversampling(int oversampling);

    /** All voices free, all lines clear, hold and performance controllers kept. */
    void silence();
    /** Something that this layer derives from its parameters has changed. */
    void markDirty() { dirty = true; }
    void onParamChange(int local);

    // ---- Events ----
    void noteOn(int key, double velocity, bool fromArp = false);
    void noteOff(int key, double releaseVelocity, bool fromArp = false);
    void setHold(bool pedal, bool button);
    void allNotesOff();
    void polyPressure(int key, double value);
    /** Key-mode change: 10 ms fade, then free. */
    void fadeAllVoices();
    void clearKeys();
    /** The key would sound on this layer (range after transpose). */
    bool accepts(int key) const;
    bool hasHold() const { return holdPedal || holdButton; }

    /** Renders one control step (interleaved stereo at the host rate, added to nothing: overwritten). */
    void render(float* out, const StepClock& clock);

    int numSounding() const;
    bool isSilent() const { return effects.isIdle() && decimatorQuiet >= Decimator::tail && numSounding() == 0; }

    // ---- State -----------------------------------------------------------------------------------------------
    int layerIndex = 0;
    double fs = 48000;
    int step = 16; ///< host samples per control step
    int os = 2;
    double dt = 16.0 / 48000.0;

    const ParamValues* params = nullptr;
    double value(int local) const { return params->now[static_cast<size_t>(layerParam(layerIndex, local))]; }
    double targetValue(int local) const { return params->target[static_cast<size_t>(layerParam(layerIndex, local))]; }
    int choice(int local) const { return static_cast<int>(value(local)); }
    bool on(int local) const { return value(local) != 0; }
    double patch(int local) const { return params->now[static_cast<size_t>(patchParam(local))]; }

    double masterTune = 0; ///< cents
    Chord chord;

    // Performance controllers of the layer
    double bend = 0, wheel = 0, pedal1 = 0, pedal2 = 0, pressure = 0;
    bool holdPedal = false, holdButton = false;

    std::array<Voice, numVoices> voices;
    std::array<Lfo, numLfos> layerLfo;
    double vibratoPhase = 0, vibratoHeld = 0, vibratoValue = 0, vibratoRise = 0;
    Random vibratoRandom;
    LayerEffects effects;
    Decimator decimator;
    int decimatorQuiet = 1 << 20;

    // PS divider masters
    std::array<double, 12> masterPhase {}, masterRate {};
    double classSpread[12] {}, classDriftFrom[12] {}, classDriftTo[12] {}, classDrift[12] {}, classDriftTime = 0;
    Random classRandom;
    bool masterPrimed = false;

    // ---- Test interface ----
    bool computeEverything = false;
    bool noiseOff = false; ///< AC-E20.1
    std::array<KernelProbe*, numVoices> probes {};
    int groupSize = 0; ///< 4 or 8: always this kernel, 0: the one that suits the number of voices
    bool forceSources = false;
    std::array<double, numSources> forced {}; ///< NaN: not forced

private:
    struct HeldKey
    {
        int key = 0;
        double velocity = 0;
        bool physical = true; ///< false: the key is up, its key-up deferred by hold
        bool arp = false;
    };
    struct Slot
    {
        int src, dst;
        double amount;
    };

    // ---- Derived from the parameters, refreshed when dirty ----
    struct Derived
    {
        Slot slots[numSlots] {};
        int numActiveSlots = 0;
        bool dstUsed[numDestinations] {};
        bool srcNeeded[numSources] {};
        double semitones[3] {}; ///< feet + semi (+ low range)
        bool follows[3] {};
        double oscLfoCents = 0, fltLfoOctaves = 0, ampLfoDepth = 0;
        double vibDepth = 0, vibWheel = 0, vibPress = 0;
        double envBase[numEnvs][3] {};  ///< attack, decay, release times of the position
        double envLimit[numEnvs][3] {}; ///< longest times after all factors
        LfoSettings lfo[numLfos];
        double lfoRate[numLfos] {};
        double logCutoff = 0, logHighpass = 0;
        bool anyDivider = false;
        ResolvedFilter filter { FilterCore::Ota, ModeLP4, false };
    } derived;
    bool dirty = true;

    // Filter as it runs now; it changes with a fade when the core changes
    int activeStyle = 0;
    ResolvedFilter activeFilter { FilterCore::Ota, ModeLP4, false };
    double coreFade = 1;
    bool coreChanging = false;

    double variation = 0; ///< v of R-E20, with macro 7

    std::array<HeldKey, 128> held {};
    int numHeld = 0;
    int soloKey = -1; ///< sounding key in Solo and Unison
    std::uint64_t orderCounter = 0;
    int lastVoice = -1; ///< voice that started last
    int monoMode = 0;
    static constexpr int sharedMode = 3; ///< the unison that shares its voices among the held keys
    int voiceLimit = 8;

    KernelParams kernel;
    double fFilter = 192000; ///< rate at which the filter runs
    double logUnit = 0; ///< log2(440 * 2^32 / fo)
    alignas(16) float bus[2 * maxStepSamples] {};

    void refreshDerived();
    void refreshNeeded();

    // Allocation
    int findHeld(int key) const;
    void removeHeld(int index);
    void releaseKey(int key, double releaseVelocity);
    int pickKey() const;
    void startMono(int key, double velocity, bool detached, bool legatoMove);
    void shareVoices(int pressed, bool detached);
    int allocate(int note);
    void startVoice(int index, int key, int note, double velocity, bool detached, double unisonCents, double gain);
    void moveVoice(Voice& v, int key, int note, bool glides);
    void releaseVoice(Voice& v, double releaseVelocity, bool damp = false);
    void freeVoice(Voice& v);
    void layerNoteStart(bool detached);
    double uniformPhase(Voice& v, int osc, double random);

    // Control step
    void advanceLayerModulators(const StepClock& clock);
    void advanceMasters();
    void sumMatrix(Voice& v) const;
    void refreshSources(Voice& v) const;
    void applyForcedSources(Voice& v) const;
    double lfoPeakOf(int source) const;
    double sampledValue(int lfo, const std::array<double, numSources>& sources) const;
    void advanceVoice(Voice& v, const StepClock& clock, Channels& out);
    double lockedPhase(int lfo, const StepClock& clock) const;
    double lfoHz(int lfo, const Voice* v, const StepClock& clock) const;
    void setUpKernel(const Channels* starts, const Channels* ends, int count);
    double classDeviation(int pitchClass) const;
    bool filterFades();
};

} // namespace polysub
