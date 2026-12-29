#pragma once

// The oversampled voice path (R-E4 to R-E10): oscillators, sub, noise, mixer, high-pass, filter,
// amplifier and pan. Four or eight voices are computed at a time. Everything that is computed per control step
// arrives as a start and an end value per channel and is interpolated linearly.

#include "BandLimit.h"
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
    numChannels,
    numChannelSlots = (numChannels + 3) / 4 * 4
};
using Channels = std::array<float, numChannelSlots>;

inline constexpr int numPinkSections = 6;
inline constexpr int numBandSections = 3;

/** The source of the cross-modulation during one sample: pieces between its jumps, the earliest first. Along a piece
    it moves from `from` to `to` and lies above the straight line by bow u (1 - u), u running from 0 to 1. */
struct ModulationCourse
{
    static constexpr int maxPieces = 13;
    struct Piece
    {
        float begin, end; ///< samples before the end of the sample
        float from, to, bow;
    };
    int count = 0; ///< 0: the voice has just started; 1: no jump
    std::array<Piece, maxPieces> pieces {};
};

/** State of one voice in the kernel. `f` and `u` are moved to and from SIMD lanes as a block. */
struct VoiceDsp
{
    enum FloatState
    {
        FsResidue1, ///< fraction of the oscillator increment lost in rounding
        FsResidue2,
        FsResidue3,
        FsBlep,                               ///< pending samples of three oscillators and the sub
        FsDuty = FsBlep + 4 * (blepTaps - 1), ///< duty cycle of the previous sample
        FsXmodFrom = FsDuty + 3,              ///< the cross-modulation source at both ends of the previous sample
        FsXmodTo,
        FsXmodBow,                                      ///< see ModulationCourse
        FsCutoff,                                       ///< pending samples of g under audio-rate modulation
        FsCutoffHighpass = FsCutoff + blepTaps - 1,     ///< the same for the high-pass
        FsPink = FsCutoffHighpass + blepTaps - 1, ///< pink noise filter
        FsNoise = FsPink + numPinkSections, ///< held noise value
        FsDc,
        FsOutputDc, ///< the same behind the filter, for styles whose filter clips
        FsHpf1,
        FsHpf2,
        FsBand, ///< band limit in front of the filter, two states per section
        FsClipBand = FsBand + 2 * numBandSections, ///< band limit in front of the mixer's clipping
        FsClip = FsClipBand + 2 * numBandSections, ///< clipping of the mixer: last input, last output
        FsClipUp = FsClip + 2, ///< change of rate around the clipping of the mixer and around the filter
        FsClipDown = FsClipUp + numUpStates,
        FsUp = FsClipDown + numDownStates,
        FsDown = FsUp + numUpStates,
        FsLastG = FsDown + numDownStates, ///< g of the previous sample
        FsAmp,                            ///< saturation of the amplifier: last input, last output
        FsS1 = FsAmp + 2,                 ///< filter states
        FsS2,
        FsS3,
        FsS4,
        FsY1, ///< filter outputs of the previous sample (start of the Newton iteration)
        FsY2,
        FsY3,
        FsY4,
        FsBefore1, ///< and of the one before
        FsBefore2,
        FsBefore3,
        FsBefore4,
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
    ModulationCourse course;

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
        course.count = 0;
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
    int filterRate = 1;   ///< 2: the filter runs at twice the oversampled rate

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
    float logFcMin = -20, logFcMax = -1, logFhMin = -20, logFhMax = -1;
    float dcCoefficient = 0, filterDcCoefficient = 0;
    bool sineOn = false;
};

struct KernelGroup
{
    static constexpr int capacity = 8;
    int size = 4; ///< 4, or 8 where widestGroup() allows it
    VoiceDsp* voice[capacity] {};
    const Channels* start[capacity] {};
    const Channels* end[capacity] {};
    KernelProbe* probe[capacity] {};
    bool anyProbe = false;
};

/** 8 on a processor with AVX2 and FMA, otherwise 4. */
int widestGroup();

/** Adds the group's output to `bus` (interleaved stereo, numSamples frames). */
void renderGroup(const KernelParams& params, const KernelGroup& group, float* bus);
void renderFour(const KernelParams& params, const KernelGroup& group, float* bus);
void renderEight(const KernelParams& params, const KernelGroup& group, float* bus);

/** Largest number of oversampled samples in a control step. */
inline constexpr int maxStepSamples = 256;

} // namespace polysub
