#pragma once

// The oversampled voice path (R-E4 to R-E10): oscillators, sub, noise, mixer, high-pass, filter,
// amplifier and pan. Four voices are computed at a time. Everything that is computed per control step
// arrives as a start and an end value per channel and is interpolated linearly.

#include "Styles.h"

#include <array>
#include <cstdint>

namespace polysub
{

/** Interpolated control channels of one voice. */
enum Channel
{
    ChInc1, ///< oscillator increments in 2^32 per cycle, per oversampled sample
    ChInc2,
    ChInc3,
    ChPitch1, ///< log2 of the increment before the tracking error of R-E3 (for audio-rate modulation)
    ChPitch2,
    ChPitch3,
    ChDuty1, ///< duty cycle without audio-rate modulation, not yet clamped
    ChDuty2,
    ChDuty3,
    ChLevel1,
    ChLevel2,
    ChLevel3,
    ChSub,
    ChNoise,
    ChXmod,   ///< a_o of R-E7
    ChXmodPitch1, ///< the same in octaves for the exponential modulation of Oscillators 1 and 2
    ChXmodPitch2,
    ChG,      ///< tan(pi fc / fo) of the main filter
    ChLogFc,  ///< log2(fc / fo)
    ChHpfG,   ///< the same for the high-pass
    ChLogFh,
    ChHpfDamp, ///< 1 / Q of the high-pass
    ChRes,     ///< k, 1/Q or K
    ChLeft,
    ChRight,
    ChSine, ///< gain of the sine added after the filter, before the amplifier
    numChannels
};
using Channels = std::array<float, numChannels>;

inline constexpr int numPinkSections = 6;
inline constexpr int numBandSections = 3;

/** State of one voice in the kernel. `f` and `u` are moved to and from SIMD lanes as a block. */
struct VoiceDsp
{
    enum FloatState
    {
        FsResidue1, ///< fraction of the oscillator increment lost in rounding
        FsResidue2,
        FsResidue3,
        FsBlep,                ///< 4 band-limiting signals (three oscillators, sub) x 3 pending samples
        FsOut = FsBlep + 12,   ///< last band-limited output of each oscillator
        FsPlain = FsOut + 3,   ///< cross-modulation source without its waveform levels: 3 pending samples, last output
        FsDuty = FsPlain + 4,  ///< duty cycle of the previous sample
        FsXmodInc = FsDuty + 3, ///< increments of Oscillators 1 and 2 under audio-rate modulation, 0: none yet
        FsPink = FsXmodInc + 2, ///< pink noise filter
        FsNoise = FsPink + numPinkSections, ///< held noise value
        FsDc,
        FsOutputDc, ///< the same behind the filter, for styles whose filter clips
        FsHpf1,
        FsHpf2,
        FsBand, ///< band limit in front of Core A, two states per section
        FsClipBand = FsBand + 2 * numBandSections, ///< band limit in front of the mixer's clipping
        FsClip = FsClipBand + 2 * numBandSections, ///< clipping of the mixer: last input, last output
        FsAmp = FsClip + 2,                        ///< the same for the amplifier behind the filter
        FsS1 = FsAmp + 2,                          ///< filter states
        FsS2,
        FsS3,
        FsS4,
        FsY1, ///< filter outputs of the previous sample (start of the Newton iteration)
        FsY2,
        FsY3,
        FsY4,
        FsD1, ///< voltage across the first section in the previous sample
        FsG1, ///< and its g
        numFloatRaw,
        numFloatState = (numFloatRaw + 3) / 4 * 4
    };
    enum IntState
    {
        UsPhase1,
        UsPhase2,
        UsPhase3,
        UsSubCount,
        UsHigh1, ///< pulse state, 0 or ~0
        UsHigh2,
        UsHigh3,
        UsNoise, ///< xorshift32 of stream 5
        UsFloor, ///< xorshift32 of stream 6
        numIntRaw,
        numIntState = (numIntRaw + 3) / 4 * 4
    };
    alignas(16) float f[numFloatState] {};
    alignas(16) std::uint32_t u[numIntState] {};

    void clearFilter()
    {
        for (int i = FsDc; i <= FsG1; ++i)
            f[i] = 0;
    }
    void clearCore()
    {
        for (int i = FsBand; i <= FsG1; ++i)
            f[i] = 0;
    }
    void clearBlep()
    {
        for (int i = FsBlep; i < FsDuty; ++i)
            f[i] = 0;
        f[FsXmodInc] = f[FsXmodInc + 1] = 0;
    }
};

/** Taps of the test interface (SPEC.md §9.4) for one voice; null pointers are ignored. Each buffer
    receives the oversampled samples of one control step. */
struct KernelProbe
{
    const float* inject = nullptr; ///< replaces the mixer output
    bool forceSource = false;      ///< replaces the cross-modulation source signal
    float forcedSource = 0;
    float* oscillator[3] = { nullptr, nullptr, nullptr };
    float* mixer = nullptr;
    float* highpass = nullptr;
    float* filter = nullptr;
    float* voice = nullptr; ///< before pan
};

enum WaveBits
{
    WaveSaw = 1,
    WavePulse = 2,
    WaveTri = 4,
    WaveSine = 8
};

/** What all voices of a layer share during one control step. */
struct KernelParams
{
    int numSamples = 0;   ///< oversampled samples in the control step
    int oversampling = 2;

    bool oscOn[3] {};
    int waves[3] {};
    WaveLevels levels[3] {};
    float tracking[3] {}; ///< v * tau * fo / 2^32
    float dutyMin[3] {};
    bool sync = false;

    bool subOn = false, subTwo = false;
    bool noiseOn = false, pink = false;
    std::array<float, numPinkSections> pinkPole {}, pinkZero {};
    float whiteGain = 0, pinkGain = 0;

    bool xmodOn = false; ///< any audio-rate destination with an amount
    int xmodSource = 1;  ///< 1 or 2 (oscillator 2 or 3)
    bool xmodPlain = false; ///< the source's levels are not all 1, so it is computed a second time without them (R-E7)
    bool xmodPitch[2] {}, xmodWidth[2] {};
    bool xmodFilter = false, xmodLinear = false;

    enum class Highpass
    {
        bypass,
        slope6,
        slope12
    };
    Highpass highpass = Highpass::bypass;
    bool linkXmod = false; ///< the high-pass follows the audio-rate cutoff modulation

    FilterCore core = FilterCore::Ota;
    bool threeSections = false; ///< Core A without its first section
    bool averaged = false; ///< Core A averages the current of its first section over each sample
    float vs = 1, vf = 1, compensation = 0;
    float mixerLimit = 0;         ///< the oscillator sum clips here; 0: never
    float ampVs = 0, ampPeak = 0; ///< saturation and highest output of the amplifier behind the filter; 0: linear
    float biasS = 0, biasF = 0; ///< asymmetry of the sections and of the feedback of Core A in OTA form
    float clip = 0;             ///< clipping level of the filter output, 0: none
    float bandG = 0; ///< tan(pi f / fo) of the band limit in front of Core A
    int svfMode = 0; ///< FilterMode of Core B
    std::array<float, 5> weights {};
    float logFcMin = -20, logFcMax = -1, logFhMin = -20;
    float dcCoefficient = 0;
    bool sineOn = false;
};

struct KernelGroup
{
    static constexpr int size = 4;
    VoiceDsp* voice[size] {};
    const Channels* start[size] {};
    const Channels* end[size] {};
    KernelProbe* probe[size] {};
    bool anyProbe = false;
};

/** Adds the group's output to `bus` (interleaved stereo, numSamples frames). */
void renderGroup(const KernelParams& params, const KernelGroup& group, float* bus);

/** Largest number of oversampled samples in a control step. */
inline constexpr int maxStepSamples = 256;

} // namespace polysub
