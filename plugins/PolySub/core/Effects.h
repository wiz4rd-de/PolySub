#pragma once

// The effect chain of one layer at the host rate (R-E18): Juno high-pass, ring modulator, resonators, two effect
// slots, delay, layer level and pan. Audio is interleaved stereo, one control step at a time.

#include "Styles.h"

#include <vector>

namespace polysub
{

/** Parameter values of one control step. */
struct EffectParams
{
    int j6HighpassStep = 0;
    bool ringOn = false;
    double ringDepth = 0, ringSpeed = 100, ringEnvDepth = 0, ringAttack = 0.001, ringDecay = 0.5;
    bool resOn = false;
    double resMix = 0, resF[3] = { 300, 1000, 3000 }, resRate = 1, resDepth = 0;
    int fxType[2] = { 0, 0 };
    double fxSpeed[2] = { 0, 0 }, fxDepth[2] = { 0, 0 }, fxMix[2] = { 1, 1 };
    bool fxTogether[2] = { false, false }; ///< J6 Chorus I+II moves both channels the same way
    bool fxMono[2] = { false, false };     ///< the P6 effects give the same signal left and right
    bool dlyOn = false;
    double dlySeconds = 0.35, dlyFeedback = 0, dlyDecay = 0, dlyMix = 0;
    double level = 1, pan = 0;
};

/** A gain that moves linearly from its last value to the new one within a control step. */
struct StepRamp
{
    float value = 0;
    bool primed = false;
    struct Line
    {
        float at, step;
        float next() { return at += step; }
    };
    Line to(double target, int n)
    {
        const auto t = static_cast<float>(target);
        if (!primed)
            value = t;
        primed = true;
        const Line line { value, (t - value) / static_cast<float>(n) };
        value = t;
        return line;
    }
};

/** Low-pass of up to two poles, with zeros where the coefficients ask for them; or a two-pole high-pass. */
struct LowPass
{
    float s1 = 0, s2 = 0;
    struct Coefficients
    {
        float g = 0, a = 0, h = 0;
        float low = 1, band = 0, high = 0; ///< shares that place the zeros; 1, 0, 0: plain bilinear low-pass
        /** Two-pole Butterworth, bilinear: falls to nothing at half the sample rate. */
        void setBilinear(double cutoff, double fs);
        /** Follows the analog filter up to half the sample rate. `q` 0: one pole. */
        void setMatched(double cutoff, double q, double fs);
        /** Two-pole high-pass, bilinear. */
        void setHighPass(double cutoff, double q, double fs);
    };
    float process(float x, const Coefficients& c)
    {
        const float hp = (x - c.a * s1 - s2) * c.h;
        const float v1 = c.g * hp, bp = v1 + s1;
        s1 = bp + v1;
        const float v2 = c.g * bp, lp = v2 + s2;
        s2 = lp + v2;
        return c.low * lp + c.band * bp + c.high * hp;
    }
};

/** Filters in series. */
struct FilterChain
{
    static constexpr int most = 3;
    LowPass::Coefficients sections[most];
    int count = 0;
    float process(float x, LowPass* states) const
    {
        for (int i = 0; i < count; ++i)
            x = states[i].process(x, sections[i]);
        return x;
    }
};

/** The high-pass of the Juno-60 on the sum of the voices: 6 dB per octave with three cutoffs, step 0 is flat (R-E18). */
class J6Highpass
{
public:
    void prepare(double sampleRate);
    void reset();
    void process(float* audio, int n, int step);
    bool isActive(int step) const { return step > 0 || fade > 0; }
    /** The input has ended, but not the output. */
    bool hasTail() const;
    /** While nothing sounds, a step is taken over at once. */
    void settle(int step);

private:
    double fs = 48000;
    float gains[numJ6HighpassSteps] {}; ///< share of the way to the input that the low-pass state moves per sample
    float gain = 0;
    double fade = 0; ///< 0..1 on the way from flat to filtered
    float state[2] {};
};

class EffectSlot
{
public:
    void prepare(double sampleRate);
    void reset();
    void process(float* audio, int n, int type, double speed, double depth, double mix, bool together, bool mono);
    bool isActive(int type) const { return type != FxOff || active != FxOff; }
    /** While nothing sounds, a type is taken over without its fade-in. */
    void settle(int type)
    {
        active = type;
        fade = type == FxOff ? 0.0 : 1.0;
    }

    /** Test interface: delays in ms of the wet paths at the end of the last control step, and the rate. */
    double currentDelayMs[3] {};
    double currentRate = 0;

private:
    static constexpr int length = 4096;
    float read(float delaySamples) const;
    float readFine(float delaySamples) const;

    double fs = 48000;
    std::vector<float> line;
    int writeAt = 0;
    /** The filters of each effect type in front of and behind its delay lines (R-E18). */
    struct Filters
    {
        FilterChain before, after;
    } filters[numFxTypes];
    LowPass beforeLine[FilterChain::most], afterTap[3][FilterChain::most];
    int active = FxOff;
    double phase = 0, secondPhase = 0;
    double fade = 0;      ///< 0..1, share of the effect
    double together = 0;  ///< 0..1, J6 Chorus I+II: from opposite to equal motion
    double monoShare = 0; ///< 0..1, P6 effects: from the stereo to the mono output
    float delayFrom[3] {};
    bool primed = false;
    StepRamp mixRamp, tapGains[4], dryMonoRamp, wetMonoRamp;
};

class StereoDelay
{
public:
    void prepare(double sampleRate);
    void reset();
    /** `audio` is replaced by input plus repeats. */
    void process(float* audio, int n, bool on, double seconds, double feedback, double decay, double mix);
    bool isActive(bool on) const { return on || gain > 0; }
    int delaySamples() const { return current; }
    float tapPeak = 0; ///< largest repeat in the last control step

private:
    float read(int channel, int delay) const;

    double fs = 48000;
    std::vector<float> line; // interleaved
    int size = 0;
    int writeAt = 0;
    int written = 0; ///< frames since the last clear; older content counts as silence
    int current = 0, next = 0;
    int crossfade = 0, crossfadeLength = 1;
    float low[2] {};
    float gain = 0; ///< on/off fade
    StepRamp mixRamp, feedbackRamp;
};

class LayerEffects
{
public:
    void prepare(double sampleRate);
    void reset();
    /** A note started while no other key of the layer was held. */
    void startRingEnvelope() { ringStage = 1; }

    /** The rate of processSource(). */
    void setSourceRate(double rate);
    /** The part in front of the decimator, for one control step in place: the J6 high-pass and the ring modulator,
        whose sidebands would fold back at the host rate. */
    void processSource(float* audio, int n, const EffectParams& p);
    /** processSource() still gives something out after its input has ended. */
    bool hasSourceTail() const { return highpass.hasTail(); }
    /** Processes one control step in place, at the host rate. `inputSilent` tells that the audio is all zero. */
    void process(float* audio, int n, const EffectParams& p, bool inputSilent);
    /** Nothing sounds any more: the block is skipped and the output is exactly zero. */
    bool isIdle() const { return idle; }

    J6Highpass highpass;
    EffectSlot slots[2];
    StereoDelay delay;
    double ringFrequency = 0; ///< test interface
    double ringEnvelope = 0;
    double resonatorFrequency[3] {};

private:
    void settle(const EffectParams& p);
    void clearResonators();
    void processRing(float* audio, int n, const EffectParams& p);
    void processResonators(float* audio, int n, const EffectParams& p);

    double fs = 48000, sourceRate = 96000;
    double ringPhase = 0;
    int ringStage = 0; ///< 1 attack, 2 decay
    double ringFade = 0, resFade = 0;
    double ringLast = 0;
    StepRamp ringDepthRamp, resMixRamp, levelLeft, levelRight;
    double resPhase = 0;
    float resG[3] {};
    bool resPrimed = false;
    float resState[2][2][3] {}; ///< [integrator][channel][filter]
    /** Two-pole high-pass in front of the resonators and their intensity control (R-E18). */
    float highG = 0, highDamp = 0, highH = 1;
    float highState[2][2] {}; ///< [integrator][channel]
    bool idle = true;
    long long quiet = 0;
};

} // namespace polysub
