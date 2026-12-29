#pragma once

// The nine styles (SPEC.md §7.1): constants and laws of oscillators, filters, envelopes and LFOs. The
// engine and the drawings of the interface use the same functions.

#include "Params.h"

#include <algorithm>
#include <array>
#include <vector>

namespace polysub
{

// ---- Reference names (SPEC.md §5.5) -------------------------------------------------------------------
struct StyleTexts
{
    const char* label;
    const char* reference;  ///< "Roland Jupiter-8"
    const char* shortName;  ///< "Jupiter-8"
    const char* oscillator; ///< one sentence each
    const char* filter;
    const char* envelope;
    const char* lfo;
    const char* filterFact;
};
const StyleTexts& styleTexts(int style);

// ---- Oscillator (R-E5) ----------------------------------------------------------------------------------
/** Level of each waveform on its way to the mixer (R-E4); the sawtooth is the reference. */
struct WaveLevels
{
    float saw = 1, pulse = 1, tri = 1, sine = 1;

    float loudest() const { return std::max({ saw, pulse, tri, sine }); }
};
struct OscStyleData
{
    double spread;   ///< cents, standard deviation
    double drift;    ///< +- cents
    double tauUs;    ///< high-frequency tracking error, microseconds
    double pwMax;
    WaveLevels levels {};
    double noise = 1; ///< gain of the noise where Oscillator 1 has this style (R-E6)
    bool lfoWidens = false; ///< an LFO only widens the pulse, from the set width upwards (R-E4)
};
const OscStyleData& oscStyle(int style);
/** Semitones by which the low-frequency switch lowers an oscillator (R-E3). */
double lowRangeSemitones(int style);
/** Octaves by which a source at 1 moves the pitch of an oscillator in this style; `amount` is 0 to 1 (R-E7). */
double crossModOctaves(int style, double amount);

// ---- Filter (R-E9) ----------------------------------------------------------------------------------------
enum class FilterCore : std::uint8_t
{
    Ota,       ///< Core A, OTA form
    Ladder,    ///< Core A, ladder form
    Svf,       ///< Core B
    SallenKey  ///< Core C
};

enum FilterMode : std::uint8_t
{
    ModeLP1,
    ModeLP2,
    ModeLP3,
    ModeLP4,
    ModeHP1,
    ModeHP2,
    ModeHP3,
    ModeBP2,
    ModeBP4,
    ModeNotch,
    ModePhase,
    ModeHP2LP1,
    ModeHP3LP1,
    ModeNotchLP1,
    ModePhaseLP1,
    numFilterModes
};

struct FilterStyleData
{
    double vs, vf; ///< saturation of the sections and of the feedback
    double kMax, kPow;
    double kLimit; ///< after the voice variation
    double c;      ///< bass compensation g_in = 1 + c k
    double tuneA, tuneB;
    double biasS = 0, biasF = 0; ///< asymmetry of the sections and of the feedback, relative to Vs and Vf
    double clip = 0;             ///< clipping level of the output; 0: none
    // Stages of the Memorymoog around the ladder (R-E6, R-E10)
    double mixerLimit = 0; ///< level at which the sum of the oscillators clips; 0: the mixer does not limit
    double ampVs = 0;      ///< saturation of the amplifier behind the filter; 0: it is linear
    double ampPeak = 0;    ///< highest level that this amplifier lets through
    double highest = 0.47; ///< limit of the cutoff including the tuning, over fo
    bool averaged = false; ///< the current of the first section is averaged over each sample
};
const FilterStyleData& filterStyle(int style);

/** What the engine really runs for a style and a mode parameter. */
struct ResolvedFilter
{
    FilterCore core;
    int mode;
    bool fallback; ///< the style does not offer the chosen mode
    bool threeSections = false; ///< Core A runs without its first section
};
ResolvedFilter resolveFilter(int style, int mode);

/** The modes a style can play, each part in the order of the parameter (R-E9). */
struct FilterModes
{
    std::vector<int> original; ///< those of the reference
    std::vector<int> extended; ///< those the reference does not have
};
FilterModes filterModes(int style);

/** Core A: k(r). Core B: Q(r). Core C: K(r). */
double filterResonance(int style, FilterCore core, double r);
/** Above this Q the band-pass of Core B is no longer turned down further. */
inline constexpr double bandpassQ = 12.0;
/** Correction of the self-oscillation pitch of Core A; 1 for the other cores and for three sections. */
double filterTune(int style, const ResolvedFilter& filter, double k);
/** Mode weights a0..a4 of Core A, already scaled: the input node and the sections that are in the circuit. */
const std::array<double, 5>& modeWeights(int style, int mode);

/** Small-signal magnitude of the main filter at f (R-E9). */
double filterMagnitude(int style, int mode, double fc, double r, double f);
/** Small-signal magnitude of the high-pass at f (R-E8). */
double highpassMagnitude(bool slope12, double fh, double r, double f);
inline double highpassQ(double r) { return 0.5 * std::pow(10.0, r); }
inline constexpr int numJ6HighpassSteps = 4;
/** Cutoff in Hz of the Juno high-pass on the sum of the voices for hpf.j6Step (R-E18); 0: flat. */
double j6HighpassCutoff(int step);

// ---- Envelope (R-E11) -------------------------------------------------------------------------------------
double envAttackTime(int style, double x);
double envDecayTime(int style, double x); ///< also the release
/** Longest attack, and longest decay or release, that modulation and key follow can reach. */
double envAttackLimit(int style);
double envDecayLimit(int style);
double envAttackPosition(int style, double seconds);
double envDecayPosition(int style, double seconds);
/** Target of the exponential attack; 0 for the linear attack of M12. */
double envAttackTarget(int style);

// ---- LFO (R-E12) --------------------------------------------------------------------------------------------
double lfoRateHz(int style, double x);
double lfoRatePosition(int style, double hz);
double lfoDelaySeconds(int style, double x);
double lfoDelayPosition(int style, double seconds);
/** What the delay time means: true for the silent part before the fade-in, false for the time until full depth. */
bool lfoDelayIsSilence(int style);
/** Gain of the LFO `t` seconds after the start of the delay; 1 without a delay and for t < 0. */
double lfoDelayGain(int style, double delaySeconds, double t);

/** Top of a waveform that runs from 0 upwards in this style; 0 if it swings around zero. */
double lfoPeak(int style, int wave);
/** Waveforms of R-E12 that depend on the phase only (Triangle, Sine, Saw up, Saw down, Square): between -1 and +1,
    or between 0 and `peak` if that is above 0. */
double lfoShape(int wave, double phase, double peak = 0);
/** The same for an LFO that moves by `step` cycles per control step: its jumps and corners are spread over the control
    steps around them, so that they keep their exact time and alias less. */
double lfoShapeSmoothed(int wave, double phase, double step, double peak = 0);

// ---- Effects (R-E18) -----------------------------------------------------------------------------------------
enum FxTypeId : std::uint8_t
{
    FxOff,
    FxJ6Chorus1,
    FxJ6Chorus2,
    FxJ6Chorus12,
    FxP6Chorus,
    FxP6Phase,
    FxP6Ensemble,
    FxCsChorus,
    FxCsTremolo,
    numFxTypes
};
/** Modulation rate in Hz; for P6 Ensemble the slow one. */
double fxRateHz(int type, double speed);
double fxRatePosition(int type, double hz);

/** Effect chain set by "All styles" (R-E18, last table). */
struct StyleEffects
{
    bool ring, resonators;
    int fx1, fx2;
    bool delay;
};
StyleEffects styleEffects(int style);

/** Delay time in seconds, clamped (R-E18). */
double delaySeconds(bool sync, double freeMs, int note, int feel, double bpm);

} // namespace polysub
