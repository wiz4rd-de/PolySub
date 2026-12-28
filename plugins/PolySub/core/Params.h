#pragma once

// The one parameter table (SPEC.md §4, §9.4). The host layout, the engine, the interface, the preset
// reader and docs/PARAMETERS.md are all generated from it.

#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace polysub
{

inline constexpr int numLayers = 2;
inline constexpr int numVoices = 16; // per layer
inline constexpr int numEnvs = 5;
inline constexpr int numLfos = 5;
inline constexpr int numRamps = 4;
inline constexpr int numTracks = 3;
inline constexpr int numSlots = 20;
inline constexpr int numMacros = 8;
inline constexpr int numStyles = 9;

enum class Style : std::uint8_t
{
    J8,
    J6,
    P5,
    OB,
    M12,
    CS,
    MM,
    P6,
    PS
};

/** Local indices of the parameters of one layer, in the order of SPEC.md §4.2. */
namespace lp
{
inline constexpr int oscSync = 0, oscLfoDepth = 1, oscLfoCurve = 2, oscEnvDepth = 3;

enum OscField
{
    OscStyle,
    OscFeet,
    OscSemi,
    OscFine,
    OscSaw,
    OscPulse,
    OscTri,
    OscSine,
    OscPw,
    OscPwmSrc,
    OscPwmDepth,
    OscLevel,
    OscLfoSw,
    OscEnvSw,
    OscBendSw,
    OscKbd, // oscillators 2 and 3 only
    OscLow  // oscillators 2 and 3 only
};
/** n = 0..2 */
constexpr int osc(int n, OscField f)
{
    return 4 + (n == 0 ? 0 : 15 + 17 * (n - 1)) + static_cast<int>(f);
}

inline constexpr int subLevel = 53, subOct = 54, noiseLevel = 55, noiseColor = 56;

inline constexpr int xmodSrc = 57, xmodOscAmt = 58, xmodEnvAmt = 59, xmodContour = 60, xmodInvert = 61,
                     xmodLin = 62, xmodToOsc1 = 63, xmodToOsc2 = 64, xmodToPw1 = 65, xmodToPw2 = 66,
                     xmodToFlt = 67;

inline constexpr int hpfMode = 68, hpfCutoff = 69, hpfReso = 70, hpfLink = 71;
inline constexpr int fltStyle = 72, fltMode = 73, fltCutoff = 74, fltReso = 75, fltEnvAmt = 76, fltEnvSrc = 77,
                     fltLfoDepth = 78, fltLfoCurve = 79, fltKeyTrack = 80, fltVelAmt = 81;
inline constexpr int ampLevel = 82, ampEnvMode = 83, ampLfoDepth = 84, ampLfoCurve = 85, ampVelAmt = 86,
                     ampPan = 87, ampSpread = 88, ampSine = 89;

enum EnvField
{
    EnvStyle,
    EnvDelay,
    EnvAttack,
    EnvDecay,
    EnvSustain,
    EnvRelease,
    EnvAmp,
    EnvInit,
    EnvMode,
    EnvReset,
    EnvTrig,
    EnvGated,
    EnvKeyFollow,
    numEnvFields
};
constexpr int env(int n, EnvField f) { return 90 + static_cast<int>(numEnvFields) * n + static_cast<int>(f); }

enum LfoField
{
    LfoStyle,
    LfoRate,
    LfoSync,
    LfoDiv,
    LfoWave,
    LfoSampleSrc,
    LfoDelay,
    LfoRetrig,
    LfoScope,
    LfoPhase,
    LfoAmp,
    LfoLag,
    numLfoFields
};
constexpr int lfo(int n, LfoField f) { return 155 + static_cast<int>(numLfoFields) * n + static_cast<int>(f); }

inline constexpr int vibRate = 215, vibWave = 216, vibDepth = 217, vibWheel = 218, vibPress = 219, vibRise = 220,
                     vibCurve = 221, bendUp = 222, bendDown = 223, bendFlt = 224, pressCutoff = 225,
                     pressLevel = 226, kbdBrillLow = 227, kbdBrillHigh = 228, kbdLevelLow = 229,
                     kbdLevelHigh = 230;

inline constexpr int voiceCount = 231, voiceAssign = 232, voiceDamp = 233, voiceMono = 234, voicePriority = 235,
                     voiceLegato = 236, voiceUniVoices = 237, voiceUniDetune = 238, voiceVariation = 239,
                     voiceChord = 240, glideMode = 241, glideTime = 242, glideCurve = 243, glideGliss = 244;

enum RampField
{
    RampTime,
    RampTrig,
    RampGated
};
constexpr int ramp(int n, RampField f) { return 245 + 3 * n + static_cast<int>(f); }
constexpr int trkSrc(int n) { return 257 + 6 * n; }
constexpr int trkPoint(int n, int p) { return 258 + 6 * n + p; } // p = 0..4
inline constexpr int lagSrc = 275, lagRate = 276, lagMode = 277, lagLegato = 278;

enum SlotField
{
    SlotSrc,
    SlotDst,
    SlotAmt,
    SlotCurve
};
constexpr int mx(int n, SlotField f) { return 279 + 4 * n + static_cast<int>(f); }

inline constexpr int ringOn = 359, ringDepth = 360, ringSpeed = 361, ringEnvDepth = 362, ringAttack = 363,
                     ringDecay = 364, resOn = 365, resMix = 366, resF1 = 367, resF2 = 368, resF3 = 369,
                     resRate = 370, resDepth = 371;

enum FxField
{
    FxType,
    FxSpeed,
    FxDepth,
    FxMix
};
constexpr int fx(int k, FxField f) { return 372 + 4 * k + static_cast<int>(f); }
inline constexpr int dlyOn = 380, dlySync = 381, dlyTime = 382, dlyNote = 383, dlyFeel = 384, dlyFeedback = 385,
                     dlyDecay = 386, dlyMix = 387;
inline constexpr int layerLevel = 388, layerPan = 389, layerTranspose = 390, layerDetune = 391, layerChannel = 392;

/** Number of layer parameters of the first release. */
inline constexpr int firstCount = 393;
/** Parameters added since. The table holds them behind all parameters of the first release, first those of
    layer A, then those of layer B, so that the older ones keep their place in the host's list. */
inline constexpr int addedCount = 6;

constexpr int fxJ6Motion(int k) { return firstCount + k; }
inline constexpr int hpfJ6Step = firstCount + 2;
constexpr int fxP6Output(int k) { return firstCount + 3 + k; }
inline constexpr int oscConstantSum = firstCount + 5;

inline constexpr int count = firstCount + addedCount;
} // namespace lp

/** Local indices of the patch parameters, SPEC.md §4.3. */
namespace pp
{
inline constexpr int keyMode = 0, split = 1, balance = 2, volume = 3, tempo = 4;
constexpr int scale(int k) { return 5 + k; }  // k = 0..11
constexpr int macro(int m) { return 17 + m; } // m = 0..7
inline constexpr int arpOn = 25, arpMode = 26, arpRange = 27, arpSync = 28, arpDiv = 29, arpRate = 30, arpGate = 31,
                     arpLatch = 32, arpTarget = 33;
inline constexpr int count = 34;
} // namespace pp

inline constexpr int numParams = 2 * lp::count + pp::count;
/** Parameters of the first release: layer A, layer B, patch. */
inline constexpr int numFirstParams = 2 * lp::firstCount + pp::count;
static_assert(numFirstParams == 820);

constexpr int layerParam(int layer, int local)
{
    return local < lp::firstCount ? layer * lp::firstCount + local
                                  : numFirstParams + layer * lp::addedCount + local - lp::firstCount;
}
constexpr int patchParam(int local) { return 2 * lp::firstCount + local; }
/** 0 and 1 for the layers, 2 for the patch parameters. */
constexpr int layerOf(int index)
{
    if (index < numFirstParams)
        return index < lp::firstCount ? 0 : (index < 2 * lp::firstCount ? 1 : 2);
    return index < numFirstParams + lp::addedCount ? 0 : 1;
}
constexpr bool isLayerParam(int index) { return layerOf(index) < 2; }
constexpr int localOf(int index)
{
    return index < numFirstParams ? index - layerOf(index) * lp::firstCount
                                  : index - numFirstParams - layerOf(index) * lp::addedCount + lp::firstCount;
}
/** The release that brought a parameter, counted from 1. Hosts use it to keep the order (AU). */
constexpr int versionHint(int index) { return index < numFirstParams ? 1 : 2; }

/** SPEC.md §4.1. Depth and Position parameters store the position itself. */
enum class Law : std::uint8_t
{
    Lin,
    Exp,
    Pow,
    Bip,
    Gain,
    Int,
    Choice,
    Switch,
    Depth,   ///< depth law with a curve parameter, full scale in b
    Position ///< law depends on the style of the stage
};

enum class Unit : std::uint8_t
{
    None,
    Percent,       ///< value 0..1 or -1..1 shown in %
    PercentPlain,  ///< value is already a percentage
    Hertz,
    Seconds,
    Milliseconds,  ///< value in ms
    Cents,
    Semitones,
    Octaves,
    Decibels,
    Bpm,
    StepsPerSecond,
    NoteName,
    Volt,          ///< -1..+1 shown as signed %
    StyleTime,     ///< from the envelope or LFO style
    StyleRate,
    FxSpeed,
    SlotAmount,
    StartLevel     ///< env.init, shown as a negative percentage
};

struct ParamInfo
{
    std::string id;   ///< e.g. "a.osc1.pw"
    std::string name; ///< full name, e.g. "Osc 1 Pulse width" (without the layer)
    Law law = Law::Lin;
    double a = 0, b = 1, p = 1;
    const std::vector<std::string>* labels = nullptr; ///< Choice only; what preset files store
    const std::vector<std::string>* names = nullptr;  ///< Choice only; what the interface and the host show
    double defaultPosition = 0;
    Unit unit = Unit::None;
    std::string panel;
    bool smoothed = false;
    int curveParam = -1; ///< global index of the curve parameter of a Depth parameter
    int styleParam = -1; ///< global index of the style parameter of a Position parameter

    bool isDiscrete() const { return law == Law::Int || law == Law::Choice || law == Law::Switch; }
    int numSteps() const; ///< number of values of a discrete parameter, 0 for continuous ones
    double valueAt(double position) const;
    double positionOf(double value) const;
    int indexAt(double position) const; ///< discrete parameters
    double positionOfIndex(int index) const;
    /** The position as the host parameter keeps it: exact steps for discrete parameters, multiples of
        2^-20 for the others. Every way into the engine uses this, so that a restored state is equal
        bit by bit (R-P2). */
    double hosted(double position) const;
};

const std::vector<ParamInfo>& paramTable();
inline const ParamInfo& paramInfo(int index) { return paramTable()[static_cast<size_t>(index)]; }
/** -1 when unknown. */
int findParam(std::string_view id);

// ---- Lists ------------------------------------------------------------------------------------------

const std::vector<std::string>& styleLabels();
const std::vector<std::string>& curveLabels();
const std::vector<std::string>& filterModeLabels();
/** "Low-pass 24 dB/oct" for LP4 (R-E9). */
const std::vector<std::string>& filterModeNames();
const std::vector<std::string>& sourceLabels();
const std::vector<std::string>& destinationLabels();
const std::vector<std::string>& divisionLabels();
const std::vector<std::string>& fxTypeLabels();

inline constexpr double divisionQuarters[17] = { 32.0, 16.0, 8.0,       4.0,   3.0, 2.0,       4.0 / 3.0, 1.5,  1.0,
                                                 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0, 0.125 };

inline constexpr double curveExponent[4] = { 1.0, 1.5, 2.0, 3.0 };
/** Depth law of R-M3 without the full scale. */
inline double curvePow(double x, int curve)
{
    switch (curve)
    {
        case 0: return x;
        case 1: return x * std::sqrt(x);
        case 2: return x * x;
        default: return x * x * x;
    }
}

enum Source : std::uint8_t
{
    SrcNone,
    SrcKey,
    SrcLag,
    SrcVelocity,
    SrcReleaseVelocity,
    SrcPressure,
    SrcTrack1,
    SrcTrack2,
    SrcTrack3,
    SrcRamp1,
    SrcRamp2,
    SrcRamp3,
    SrcRamp4,
    SrcEnv1,
    SrcEnv2,
    SrcEnv3,
    SrcEnv4,
    SrcEnv5,
    SrcLfo1,
    SrcLfo2,
    SrcLfo3,
    SrcLfo4,
    SrcLfo5,
    SrcVibrato,
    SrcBend,
    SrcWheel,
    SrcPedal1,
    SrcPedal2,
    numSources
};

enum Destination : std::uint8_t
{
    DstNone,
    DstPitch,
    DstOsc1Pitch,
    DstOsc2Pitch,
    DstOsc3Pitch,
    DstOsc1Pw,
    DstOsc2Pw,
    DstOsc3Pw,
    DstOsc1Level,
    DstOsc2Level,
    DstOsc3Level,
    DstSubLevel,
    DstNoiseLevel,
    DstXmod,
    DstHpf,
    DstCutoff,
    DstResonance,
    DstAmp,
    DstPan,
    DstLagRate,
    DstEnv1Delay,
    DstLfo1Rate = DstEnv1Delay + 25,
    numDestinations = DstLfo1Rate + 10
};
static_assert(numDestinations == 55 && numSources == 28);

/** The destination whose panel control is the layer parameter `local`, or DstNone. */
Destination destinationOfParam(int local);
/** The layer parameter that represents a destination on the panel, or -1 (Pitch: the LFO pitch knob). */
int paramOfDestination(int destination);

} // namespace polysub
