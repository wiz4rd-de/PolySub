#include "Params.h"

#include <algorithm>
#include <unordered_map>

namespace polysub
{

namespace
{
using Labels = std::vector<std::string>;

#define PS_PRIME "\xe2\x80\xb2"
#define PS_MINUS "\xe2\x88\x92"

const Labels feetLabels { "32" PS_PRIME, "16" PS_PRIME, "8" PS_PRIME, "4" PS_PRIME, "2" PS_PRIME };
const Labels pwmSrcLabels { "Off", "LFO 1", "LFO 2", "Env 1" };
const Labels subOctLabels { PS_MINUS "1", PS_MINUS "2" };
const Labels noiseLabels { "White", "Pink" };
const Labels xmodSrcLabels { "Osc 2", "Osc 3" };
const Labels hpfModeLabels { "6 dB", "12 dB" };
const Labels envSrcLabels { "Env 1", "Env 2" };
const Labels ampModeLabels { "Env 2", "Gate" };
const Labels envModeLabels { "Normal", "Freerun", "DADR" };
const Labels trigLabels { "Single", "Multi", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "LFO 5" };
const Labels lfoWaveLabels { "Triangle", "Sine", "Saw up", "Saw down", "Square", "Random", "Noise", "Sample" };
const Labels retrigLabels { "Off", "Single", "Multi" };
const Labels scopeLabels { "Voice", "Layer" };
const Labels vibWaveLabels { "Sine", "Triangle", "Square", "Random" };
const Labels assignLabels { "Rotate", "Reassign", "Reset" };
const Labels monoLabels { "Poly", "Solo", "Unison", "Shared" };
const Labels priorityLabels { "Last", "Low", "High" };
const Labels glideModeLabels { "Off", "On", "Legato" };
const Labels glideCurveLabels { "Linear", "Exponential", "Equal time" };
const Labels j6MotionLabels { "Opposite", "Together" };
const Labels p6OutputLabels { "Stereo", "Mono" };
const Labels j6StepLabels { "0", "1", "2", "3" };
const Labels dlyNoteLabels { "1/4", "1/8", "1/16" };
const Labels dlyFeelLabels { "Straight", "Triplet", "Dotted" };
const Labels keyModeLabels { "Single", "Layer", "Split" };
const Labels arpModeLabels { "Up", "Down", "Up/Down exclusive", "Up/Down inclusive", "Random" };
const Labels arpTargetLabels { "A", "B", "Both" };

const Labels& channelLabels()
{
    static const Labels labels = []
    {
        Labels l { "All" };
        for (int i = 1; i <= 16; ++i)
            l.push_back(std::to_string(i));
        return l;
    }();
    return labels;
}

/** Appends the table rows of one scope. */
struct Builder
{
    std::vector<ParamInfo>& out;
    std::string scope;
    std::string panel;
    int base; ///< global index of the scope's first parameter

    ParamInfo& add(const std::string& id, const std::string& name, Law law, double a, double b, double p, Unit unit)
    {
        ParamInfo info;
        info.id = scope + "." + id;
        info.name = name;
        info.law = law;
        info.a = a;
        info.b = b;
        info.p = p;
        info.unit = unit;
        info.panel = panel;
        info.smoothed = law == Law::Lin || law == Law::Exp || law == Law::Pow || law == Law::Bip || law == Law::Gain
                        || law == Law::Depth;
        out.push_back(info);
        return out.back();
    }

    void lin(const std::string& id, const std::string& name, double a, double b, double def, Unit unit)
    {
        auto& i = add(id, name, Law::Lin, a, b, 1, unit);
        i.defaultPosition = i.positionOf(def);
    }
    void exp(const std::string& id, const std::string& name, double a, double b, double def, Unit unit)
    {
        auto& i = add(id, name, Law::Exp, a, b, 1, unit);
        i.defaultPosition = i.positionOf(def);
    }
    ParamInfo& pow(const std::string& id, const std::string& name, double p, double a, double b, double def, Unit unit)
    {
        auto& i = add(id, name, Law::Pow, a, b, p, unit);
        i.defaultPosition = i.positionOf(def);
        return i;
    }
    void bip(const std::string& id, const std::string& name, double p, double m, Unit unit)
    {
        add(id, name, Law::Bip, -m, m, p, unit).defaultPosition = 0.5;
    }
    void gain(const std::string& id, const std::string& name, double defPos)
    {
        add(id, name, Law::Gain, 0, 1, 2, Unit::Percent).defaultPosition = defPos;
    }
    void integer(const std::string& id, const std::string& name, int a, int b, int def, Unit unit)
    {
        auto& i = add(id, name, Law::Int, a, b, 1, unit);
        i.defaultPosition = i.positionOf(def);
    }
    ParamInfo& choice(const std::string& id, const std::string& name, const Labels& labels, int def)
    {
        auto& i = add(id, name, Law::Choice, 0, static_cast<double>(labels.size()) - 1, 1, Unit::None);
        i.labels = i.names = &labels;
        i.defaultPosition = i.positionOfIndex(def);
        return i;
    }
    void sw(const std::string& id, const std::string& name, bool def)
    {
        add(id, name, Law::Switch, 0, 1, 1, Unit::None).defaultPosition = def ? 1.0 : 0.0;
    }
    void depth(const std::string& id, const std::string& name, double fullScale, double defPos, Unit unit,
               int curveLocal)
    {
        auto& i = add(id, name, Law::Depth, 0, fullScale, 1, unit);
        i.defaultPosition = defPos;
        i.curveParam = base + curveLocal;
    }
    void position(const std::string& id, const std::string& name, double defPos, Unit unit, int styleLocal)
    {
        auto& i = add(id, name, Law::Position, 0, 1, 1, unit);
        i.defaultPosition = defPos;
        i.styleParam = base + styleLocal;
    }
};

void addLayer(std::vector<ParamInfo>& out, const std::string& scope, int base)
{
    Builder t { out, scope, "Oscillators", base };
    t.sw("osc.sync", "Sync 2 to 1", false);
    t.depth("osc.lfoDepth", "LFO 1 to pitch", 1200, 0, Unit::Cents, lp::oscLfoCurve);
    t.choice("osc.lfoCurve", "LFO 1 to pitch curve", curveLabels(), 3);
    t.bip("osc.envDepth", "Env 1 to pitch", 2, 36, Unit::Semitones);
    for (int n = 1; n <= 3; ++n)
    {
        const auto id = "osc" + std::to_string(n) + ".";
        const auto name = "Osc " + std::to_string(n) + " ";
        t.choice(id + "style", name + "character", styleLabels(), 0);
        t.choice(id + "feet", name + "range", feetLabels, 2);
        t.integer(id + "semi", name + "semitones", -12, 12, 0, Unit::Semitones);
        t.bip(id + "fine", name + "fine tune", 2, 100, Unit::Cents);
        t.sw(id + "saw", name + "sawtooth", true);
        t.sw(id + "pulse", name + "pulse", false);
        t.sw(id + "tri", name + "triangle", false);
        t.sw(id + "sine", name + "sine", false);
        t.lin(id + "pw", name + "pulse width", 0, 1, 0, Unit::Percent);
        t.choice(id + "pwmSrc", name + "PWM from", pwmSrcLabels, 0);
        t.lin(id + "pwmDepth", name + "PWM depth", 0, 1, 0, Unit::Percent);
        t.gain(id + "level", name + "level", n == 1 ? 1.0 : 0.0);
        t.sw(id + "lfoSw", name + "follows LFO", true);
        t.sw(id + "envSw", name + "follows envelope", true);
        t.sw(id + "bendSw", name + "follows bend", true);
        if (n > 1)
        {
            t.sw(id + "kbd", name + "follows keys", true);
            t.sw(id + "low", name + "low range", false);
        }
    }
    t.gain("sub.level", "Sub level", 0);
    t.choice("sub.oct", "Sub octave", subOctLabels, 0);
    t.gain("noise.level", "Noise level", 0);
    t.choice("noise.color", "Noise colour", noiseLabels, 0);

    t.panel = "Cross-mod";
    t.choice("xmod.src", "Cross-mod source", xmodSrcLabels, 0);
    t.pow("xmod.oscAmt", "Cross-mod oscillator amount", 2, 0, 1, 0, Unit::Percent);
    t.bip("xmod.envAmt", "Cross-mod Env 1 amount", 2, 1, Unit::Volt);
    t.sw("xmod.contour", "Cross-mod shaped by Env 1", false);
    t.sw("xmod.invert", "Cross-mod invert", false);
    t.sw("xmod.lin", "Cross-mod linear FM", false);
    t.sw("xmod.toOsc1", "Cross-mod to Osc 1 pitch", false);
    t.sw("xmod.toOsc2", "Cross-mod to Osc 2 pitch", false);
    t.sw("xmod.toPw1", "Cross-mod to Osc 1 pulse width", false);
    t.sw("xmod.toPw2", "Cross-mod to Osc 2 pulse width", false);
    t.sw("xmod.toFlt", "Cross-mod to filter cutoff", false);

    t.panel = "Filter";
    t.choice("hpf.mode", "High-pass slope", hpfModeLabels, 0);
    t.exp("hpf.cutoff", "High-pass cutoff", 10, 10000, 10, Unit::Hertz);
    t.lin("hpf.reso", "High-pass resonance", 0, 1, 0, Unit::Percent);
    t.sw("hpf.link", "High-pass moves with filter", false);
    t.choice("flt.style", "Filter character", styleLabels(), 0);
    t.choice("flt.mode", "Filter mode", filterModeLabels(), 3).names = &filterModeNames();
    t.exp("flt.cutoff", "Cutoff", 20, 20000, 20000, Unit::Hertz);
    t.lin("flt.reso", "Resonance", 0, 1, 0, Unit::Percent);
    t.bip("flt.envAmt", "Envelope to cutoff", 2, 10, Unit::Octaves);
    t.choice("flt.envSrc", "Filter envelope", envSrcLabels, 0);
    t.depth("flt.lfoDepth", "LFO 1 to cutoff", 5, 0, Unit::Octaves, lp::fltLfoCurve);
    t.choice("flt.lfoCurve", "LFO 1 to cutoff curve", curveLabels(), 2);
    t.lin("flt.keyTrack", "Key tracking", 0, 150, 50, Unit::PercentPlain);
    t.bip("flt.velAmt", "Velocity to cutoff", 1, 5, Unit::Octaves);

    t.panel = "Amp";
    t.gain("amp.level", "Voice level", 0.8);
    t.choice("amp.envMode", "Amplifier contour", ampModeLabels, 0);
    t.depth("amp.lfoDepth", "LFO 1 to level", 1, 0, Unit::Percent, lp::ampLfoCurve);
    t.choice("amp.lfoCurve", "LFO 1 to level curve", curveLabels(), 2);
    t.lin("amp.velAmt", "Velocity to level", 0, 1, 0.5, Unit::Percent);
    t.bip("amp.pan", "Pan", 1, 1, Unit::Volt);
    t.lin("amp.spread", "Stereo spread", 0, 1, 0, Unit::Percent);
    t.gain("amp.sine", "Post-filter sine", 0);

    t.panel = "Envelopes";
    for (int n = 0; n < numEnvs; ++n)
    {
        const auto id = "env" + std::to_string(n + 1) + ".";
        const auto name = "Env " + std::to_string(n + 1) + " ";
        const int style = lp::env(n, lp::EnvStyle);
        t.choice(id + "style", name + "character", styleLabels(), 0);
        t.pow(id + "delay", name + "delay", 3, 0, 10, 0, Unit::Seconds).smoothed = false;
        t.position(id + "attack", name + "attack", 0, Unit::StyleTime, style);
        t.position(id + "decay", name + "decay", 0.4, Unit::StyleTime, style);
        t.lin(id + "sustain", name + "sustain", 0, 1, n == 1 ? 1.0 : 0.5, Unit::Percent);
        t.position(id + "release", name + "release", 0.3, Unit::StyleTime, style);
        t.lin(id + "amp", name + "peak", 0, 1, 1, Unit::Percent);
        t.lin(id + "init", name + "start", 0, 1, 0, Unit::StartLevel);
        t.choice(id + "mode", name + "mode", envModeLabels, 0);
        t.sw(id + "reset", name + "from zero", false);
        t.choice(id + "trig", name + "trigger", trigLabels, 1);
        t.sw(id + "gated", name + "held only", true);
        t.lin(id + "keyFollow", name + "key follow", 0, 1, 0, Unit::Percent);
    }

    t.panel = "LFOs";
    for (int n = 0; n < numLfos; ++n)
    {
        const auto id = "lfo" + std::to_string(n + 1) + ".";
        const auto name = "LFO " + std::to_string(n + 1) + " ";
        const int style = lp::lfo(n, lp::LfoStyle);
        t.choice(id + "style", name + "character", styleLabels(), 0);
        t.position(id + "rate", name + "rate", 0.75, Unit::StyleRate, style);
        t.sw(id + "sync", name + "sync to tempo", false);
        t.choice(id + "div", name + "note value", divisionLabels(), 8);
        t.choice(id + "wave", name + "waveform", lfoWaveLabels, 0);
        t.choice(id + "sampleSrc", name + "sample source", sourceLabels(), 0);
        t.position(id + "delay", name + "delay", 0, Unit::StyleTime, style);
        t.choice(id + "retrig", name + "retrigger", retrigLabels, 0);
        t.choice(id + "scope", name + "scope", scopeLabels, 1);
        t.lin(id + "phase", name + "start phase", 0, 1, 0, Unit::Percent);
        t.lin(id + "amp", name + "level", 0, 1, 1, Unit::Percent);
        t.sw(id + "lag", name + "smooth", false);
    }

    t.panel = "Perform";
    t.exp("vib.rate", "Vibrato rate", 0.1, 20, 5.5, Unit::Hertz);
    t.choice("vib.wave", "Vibrato waveform", vibWaveLabels, 0);
    t.depth("vib.depth", "Vibrato always on", 1200, 0, Unit::Cents, lp::vibCurve);
    t.depth("vib.wheel", "Vibrato from wheel", 1200, 0.35, Unit::Cents, lp::vibCurve);
    t.depth("vib.press", "Vibrato from pressure", 1200, 0, Unit::Cents, lp::vibCurve);
    t.pow("vib.rise", "Vibrato rise time", 2, 0, 3, 0, Unit::Seconds);
    t.choice("vib.curve", "Vibrato depth curve", curveLabels(), 3);
    t.integer("bend.up", "Bend up", 0, 24, 2, Unit::Semitones);
    t.integer("bend.down", "Bend down", 0, 24, 2, Unit::Semitones);
    t.bip("bend.flt", "Bend to cutoff", 1, 4, Unit::Octaves);
    t.bip("press.cutoff", "Pressure to cutoff", 1, 5, Unit::Octaves);
    t.lin("press.level", "Pressure to level", 0, 1, 0, Unit::Percent);
    t.bip("kbd.brillLow", "Cutoff low keys", 1, 1, Unit::Volt);
    t.bip("kbd.brillHigh", "Cutoff high keys", 1, 1, Unit::Volt);
    t.bip("kbd.levelLow", "Level low keys", 1, 1, Unit::Volt);
    t.bip("kbd.levelHigh", "Level high keys", 1, 1, Unit::Volt);

    t.panel = "Voice";
    t.integer("voice.count", "Voices", 1, 16, 8, Unit::None);
    t.choice("voice.assign", "Assignment", assignLabels, 0);
    t.sw("voice.damp", "Damp old notes", false);
    t.choice("voice.mono", "Voice mode", monoLabels, 0);
    t.choice("voice.priority", "Note priority", priorityLabels, 0);
    t.sw("voice.legato", "Legato", false);
    t.integer("voice.uniVoices", "Unison voices", 2, 16, 4, Unit::None);
    t.pow("voice.uniDetune", "Unison detune", 2, 0, 50, 10, Unit::Cents);
    t.lin("voice.variation", "Voice variation", 0, 100, 50, Unit::PercentPlain);
    t.sw("voice.chord", "Chord memory", false);
    t.choice("glide.mode", "Glide", glideModeLabels, 0);
    t.pow("glide.time", "Glide time", 2, 0, 5, 0.2, Unit::Seconds);
    t.choice("glide.curve", "Glide curve", glideCurveLabels, 1);
    t.sw("glide.gliss", "Glide in semitone steps", false);

    t.panel = "Modifiers";
    for (int n = 1; n <= numRamps; ++n)
    {
        const auto id = "ramp" + std::to_string(n) + ".";
        const auto name = "Ramp " + std::to_string(n) + " ";
        t.pow(id + "time", name + "time", 3, 0.001, 30, 1, Unit::Seconds).smoothed = false;
        t.choice(id + "trig", name + "trigger", trigLabels, 1);
        t.sw(id + "gated", name + "held only", true);
    }
    for (int n = 1; n <= numTracks; ++n)
    {
        const auto id = "trk" + std::to_string(n) + ".";
        const auto name = "Track " + std::to_string(n) + " ";
        t.choice(id + "src", name + "input", sourceLabels(), SrcKey);
        for (int j = 1; j <= 5; ++j)
            t.lin(id + "p" + std::to_string(j), name + "point " + std::to_string(j), 0, 1, 0.25 * (j - 1),
                  Unit::Percent);
    }
    t.choice("lag.src", "Lag input", sourceLabels(), SrcKey);
    t.lin("lag.rate", "Lag time", 0, 1, 0.3, Unit::Percent);
    out.back().smoothed = false;
    t.choice("lag.mode", "Lag mode", glideCurveLabels, 0);
    t.sw("lag.legato", "Lag tied notes only", false);

    t.panel = "Matrix";
    for (int n = 1; n <= numSlots; ++n)
    {
        const auto number = (n < 10 ? "0" : "") + std::to_string(n);
        const auto id = "mx" + number + ".";
        const auto name = "Slot " + std::to_string(n) + " ";
        t.choice(id + "src", name + "source", sourceLabels(), 0);
        t.choice(id + "dst", name + "destination", destinationLabels(), 0);
        t.bip(id + "amt", name + "amount", 1, 1, Unit::SlotAmount);
        t.choice(id + "curve", name + "curve", curveLabels(), 0);
    }

    t.panel = "Effects";
    t.sw("ring.on", "Ring modulator", false);
    t.lin("ring.depth", "Ring modulator depth", 0, 1, 0.5, Unit::Percent);
    t.exp("ring.speed", "Ring modulator speed", 0.2, 3000, 100, Unit::Hertz);
    t.lin("ring.envDepth", "Ring modulator envelope", 0, 4, 0, Unit::Octaves);
    t.pow("ring.attack", "Ring modulator attack", 2, 0.001, 2, 0.001, Unit::Seconds);
    t.pow("ring.decay", "Ring modulator decay", 2, 0.01, 5, 0.5, Unit::Seconds);
    t.sw("res.on", "Resonators", false);
    t.lin("res.mix", "Resonator intensity", 0, 1, 0.5, Unit::Percent);
    t.exp("res.f1", "Resonator peak 1", 60, 12000, 300, Unit::Hertz);
    t.exp("res.f2", "Resonator peak 2", 60, 12000, 1000, Unit::Hertz);
    t.exp("res.f3", "Resonator peak 3", 60, 12000, 3000, Unit::Hertz);
    t.exp("res.rate", "Resonator rate", 0.1, 10, 1, Unit::Hertz);
    t.lin("res.depth", "Resonator depth", 0, 1, 0, Unit::Octaves);
    for (int k = 1; k <= 2; ++k)
    {
        const auto id = "fx" + std::to_string(k) + ".";
        const auto name = "Effect " + std::to_string(k) + " ";
        t.choice(id + "type", name + "type", fxTypeLabels(), 0);
        t.lin(id + "speed", name + "speed", 0, 1, 0.5, Unit::FxSpeed);
        t.lin(id + "depth", name + "depth", 0, 1, 0.5, Unit::Percent);
        t.lin(id + "mix", name + "mix", 0, 1, 1, Unit::Percent);
    }
    t.sw("dly.on", "Delay", false);
    t.sw("dly.sync", "Delay sync", false);
    t.exp("dly.time", "Delay time", 1, 2000, 350, Unit::Milliseconds);
    t.choice("dly.note", "Delay note value", dlyNoteLabels, 1);
    t.choice("dly.feel", "Delay note feel", dlyFeelLabels, 0);
    t.lin("dly.feedback", "Delay feedback", 0, 95, 35, Unit::PercentPlain);
    t.lin("dly.decay", "Delay decay", 0, 1, 0.3, Unit::Percent);
    t.lin("dly.mix", "Delay mix", 0, 1, 0.3, Unit::Percent);

    t.panel = "Voice";
    t.gain("layer.level", "Layer level", 1);
    t.bip("layer.pan", "Layer pan", 1, 1, Unit::Volt);
    t.integer("layer.transpose", "Layer transpose", -24, 24, 0, Unit::Semitones);
    t.bip("layer.detune", "Layer detune", 2, 100, Unit::Cents);
    t.choice("layer.channel", "Layer MIDI channel", channelLabels(), 0);
}

/** The parameters of one layer that came after the first release, in the order of lp. */
void addLayerAdditions(std::vector<ParamInfo>& out, const std::string& scope, int base)
{
    Builder t { out, scope, "Effects", base };
    for (int k = 1; k <= 2; ++k)
        t.choice("fx" + std::to_string(k) + ".j6Motion", "Effect " + std::to_string(k) + " chorus I+II motion", j6MotionLabels, 0);

    t.panel = "Filter";
    t.choice("hpf.j6Step", "Juno high-pass", j6StepLabels, 0);

    t.panel = "Effects";
    for (int k = 1; k <= 2; ++k)
        t.choice("fx" + std::to_string(k) + ".p6Output", "Effect " + std::to_string(k) + " Polysix output", p6OutputLabels, 0);

    t.panel = "Oscillators";
    t.sw("osc.constantSum", "Constant oscillator sum", false);
}

void addPatch(std::vector<ParamInfo>& out, int base)
{
    Builder t { out, "p", "Header", base };
    t.choice("keyMode", "Key mode", keyModeLabels, 0);
    t.integer("split", "Split point", 0, 127, 60, Unit::NoteName);
    t.bip("balance", "Balance A/B", 1, 1, Unit::Volt);
    t.lin("volume", "Volume", -24, 6, 0, Unit::Decibels);
    t.panel = "Play";
    t.lin("tempo", "Tempo", 30, 300, 120, Unit::Bpm);
    t.panel = "Tuning";
    static const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int k = 0; k < 12; ++k)
        t.bip("scale" + std::to_string(k), std::string("Tuning ") + noteNames[k], 1, 100, Unit::Cents);
    t.panel = "Play";
    static const char* const macroNames[] = { "Brightness",  "Bite",    "Rise",  "Tail",
                                              "Filter push", "Beating", "Drift", "Effect" };
    for (int m = 0; m < numMacros; ++m)
        t.bip("macro" + std::to_string(m + 1), macroNames[m], 1, 1, Unit::Volt);
    t.sw("arp.on", "Arpeggiator", false);
    t.choice("arp.mode", "Arpeggiator mode", arpModeLabels, 0);
    t.integer("arp.range", "Arpeggiator octaves", 1, 4, 1, Unit::None);
    t.sw("arp.sync", "Arpeggiator sync", true);
    t.choice("arp.div", "Arpeggiator note value", divisionLabels(), 14);
    t.exp("arp.rate", "Arpeggiator speed", 0.4, 50, 8, Unit::StepsPerSecond);
    t.lin("arp.gate", "Arpeggiator gate", 5, 100, 50, Unit::PercentPlain);
    t.sw("arp.latch", "Arpeggiator latch", false);
    t.choice("arp.target", "Arpeggiator plays layer", arpTargetLabels, 2);
}

} // namespace

const std::vector<std::string>& styleLabels()
{
    static const Labels l { "J8", "J6", "P5", "OB", "M12", "CS", "MM", "P6", "PS" };
    return l;
}
const std::vector<std::string>& curveLabels()
{
    static const Labels l { "Linear", "Soft", "Quadratic", "Cubic" };
    return l;
}
const std::vector<std::string>& filterModeLabels()
{
    static const Labels l { "LP1", "LP2",   "LP3",   "LP4",     "HP1",     "HP2",       "HP3",      "BP2",
                            "BP4", "Notch", "Phase", "HP2+LP1", "HP3+LP1", "Notch+LP1", "Phase+LP1" };
    return l;
}
const std::vector<std::string>& filterModeNames()
{
    static const Labels l { "Low-pass 6 dB/oct",
                            "Low-pass 12 dB/oct",
                            "Low-pass 18 dB/oct",
                            "Low-pass 24 dB/oct",
                            "High-pass 6 dB/oct",
                            "High-pass 12 dB/oct",
                            "High-pass 18 dB/oct",
                            "Band-pass 6 dB/oct per side",
                            "Band-pass 12 dB/oct per side",
                            "Notch",
                            "Phaser (all-pass)",
                            "High-pass 12 + low-pass 6 dB/oct",
                            "High-pass 18 + low-pass 6 dB/oct",
                            "Notch + low-pass 6 dB/oct",
                            "Phaser + low-pass 6 dB/oct" };
    return l;
}
const std::vector<std::string>& sourceLabels()
{
    static const Labels l { "None",     "Key",      "Lag",       "Velocity", "Release velocity",
                            "Pressure", "Track 1",  "Track 2",   "Track 3",  "Ramp 1",
                            "Ramp 2",   "Ramp 3",   "Ramp 4",    "Env 1",    "Env 2",
                            "Env 3",    "Env 4",    "Env 5",     "LFO 1",    "LFO 2",
                            "LFO 3",    "LFO 4",    "LFO 5",     "Vibrato",  "Bend",
                            "Mod wheel", "Pedal 1", "Pedal 2" };
    return l;
}
const std::vector<std::string>& destinationLabels()
{
    static const Labels labels = []
    {
        Labels l { "None",
                   "Pitch",
                   "Osc 1 pitch",
                   "Osc 2 pitch",
                   "Osc 3 pitch",
                   "Osc 1 pulse width",
                   "Osc 2 pulse width",
                   "Osc 3 pulse width",
                   "Osc 1 level",
                   "Osc 2 level",
                   "Osc 3 level",
                   "Sub level",
                   "Noise level",
                   "Cross-mod amount",
                   "HPF cutoff",
                   "Cutoff",
                   "Resonance",
                   "Amp level",
                   "Pan",
                   "Lag rate" };
        for (int n = 1; n <= numEnvs; ++n)
            for (const char* what : { "Delay", "Attack", "Decay", "Release", "Amp" })
                l.push_back("Env " + std::to_string(n) + " " + what);
        for (int n = 1; n <= numLfos; ++n)
            for (const char* what : { "Rate", "Amp" })
                l.push_back("LFO " + std::to_string(n) + " " + what);
        return l;
    }();
    return labels;
}
const std::vector<std::string>& divisionLabels()
{
    static const Labels l { "8/1",  "4/1",  "2/1",   "1/1",  "1/2.",  "1/2",   "1/2T", "1/4.", "1/4",
                            "1/4T", "1/8.", "1/8",   "1/8T", "1/16.", "1/16",  "1/16T", "1/32" };
    return l;
}
const std::vector<std::string>& fxTypeLabels()
{
    static const Labels l { "Off",      "J6 Chorus I", "J6 Chorus II", "J6 Chorus I+II", "P6 Chorus",
                            "P6 Phase", "P6 Ensemble", "CS Chorus",    "CS Tremolo" };
    return l;
}

const std::vector<ParamInfo>& paramTable()
{
    static const std::vector<ParamInfo> table = []
    {
        std::vector<ParamInfo> t;
        t.reserve(static_cast<size_t>(numParams));
        addLayer(t, "a", 0);
        addLayer(t, "b", lp::firstCount);
        addPatch(t, 2 * lp::firstCount);
        addLayerAdditions(t, "a", 0);
        addLayerAdditions(t, "b", lp::firstCount);
        return t;
    }();
    return table;
}

int findParam(std::string_view id)
{
    static const std::unordered_map<std::string_view, int> map = []
    {
        std::unordered_map<std::string_view, int> m;
        const auto& t = paramTable();
        for (size_t i = 0; i < t.size(); ++i)
            m.emplace(t[i].id, static_cast<int>(i));
        return m;
    }();
    const auto it = map.find(id);
    return it == map.end() ? -1 : it->second;
}

int ParamInfo::numSteps() const
{
    switch (law)
    {
        case Law::Int:
        case Law::Choice: return static_cast<int>(b - a) + 1;
        case Law::Switch: return 2;
        default: return 0;
    }
}

int ParamInfo::indexAt(double x) const
{
    const int n = numSteps();
    return std::clamp(static_cast<int>(std::lround(x * (n - 1))), 0, n - 1);
}

double ParamInfo::positionOfIndex(int index) const
{
    const int n = numSteps();
    return n > 1 ? static_cast<double>(std::clamp(index, 0, n - 1)) / (n - 1) : 0.0;
}

double ParamInfo::hosted(double x) const
{
    if (isDiscrete())
        return positionOfIndex(indexAt(x));
    constexpr double steps = 1048576.0;
    return std::round(std::clamp(x, 0.0, 1.0) * steps) / steps;
}

double ParamInfo::valueAt(double x) const
{
    x = std::clamp(x, 0.0, 1.0);
    switch (law)
    {
        case Law::Lin: return a + (b - a) * x;
        case Law::Exp: return a * std::pow(b / a, x);
        case Law::Pow: return a + (b - a) * std::pow(x, p);
        case Law::Bip:
        {
            const double u = 2 * x - 1;
            const double m = p == 1.0 ? std::abs(u) : std::pow(std::abs(u), p);
            return u < 0 ? -b * m : b * m;
        }
        case Law::Gain: return x * x;
        case Law::Int: return a + indexAt(x);
        case Law::Choice:
        case Law::Switch: return indexAt(x);
        case Law::Depth:
        case Law::Position: return x;
    }
    return 0;
}

double ParamInfo::positionOf(double v) const
{
    double x = 0;
    switch (law)
    {
        case Law::Lin: x = (v - a) / (b - a); break;
        case Law::Exp: x = v <= a ? 0.0 : std::log(v / a) / std::log(b / a); break;
        case Law::Pow: x = v <= a ? 0.0 : std::pow((v - a) / (b - a), 1.0 / p); break;
        case Law::Bip:
        {
            const double u = std::pow(std::min(1.0, std::abs(v) / b), 1.0 / p);
            x = 0.5 + 0.5 * (v < 0 ? -u : u);
            break;
        }
        case Law::Gain: x = std::sqrt(std::max(0.0, v)); break;
        case Law::Int: return positionOfIndex(static_cast<int>(std::lround(v - a)));
        case Law::Choice:
        case Law::Switch: return positionOfIndex(static_cast<int>(std::lround(v)));
        case Law::Depth:
        case Law::Position: x = v; break;
    }
    return std::clamp(x, 0.0, 1.0);
}

int paramOfDestination(int d)
{
    switch (d)
    {
        case DstOsc1Pitch: return lp::osc(0, lp::OscFine);
        case DstOsc2Pitch: return lp::osc(1, lp::OscFine);
        case DstOsc3Pitch: return lp::osc(2, lp::OscFine);
        case DstOsc1Pw: return lp::osc(0, lp::OscPw);
        case DstOsc2Pw: return lp::osc(1, lp::OscPw);
        case DstOsc3Pw: return lp::osc(2, lp::OscPw);
        case DstOsc1Level: return lp::osc(0, lp::OscLevel);
        case DstOsc2Level: return lp::osc(1, lp::OscLevel);
        case DstOsc3Level: return lp::osc(2, lp::OscLevel);
        case DstSubLevel: return lp::subLevel;
        case DstNoiseLevel: return lp::noiseLevel;
        case DstXmod: return lp::xmodOscAmt;
        case DstHpf: return lp::hpfCutoff;
        case DstCutoff: return lp::fltCutoff;
        case DstResonance: return lp::fltReso;
        case DstAmp: return lp::ampLevel;
        case DstPan: return lp::ampPan;
        case DstLagRate: return lp::lagRate;
        default: break;
    }
    if (d == DstPitch)
        return lp::oscLfoDepth;
    if (d >= DstEnv1Delay && d < DstLfo1Rate)
    {
        static constexpr lp::EnvField fields[] = { lp::EnvDelay, lp::EnvAttack, lp::EnvDecay, lp::EnvRelease,
                                                   lp::EnvAmp };
        const int i = d - DstEnv1Delay;
        return lp::env(i / 5, fields[i % 5]);
    }
    if (d >= DstLfo1Rate && d < numDestinations)
    {
        const int i = d - DstLfo1Rate;
        return lp::lfo(i / 2, i % 2 == 0 ? lp::LfoRate : lp::LfoAmp);
    }
    return -1;
}

Destination destinationOfParam(int local)
{
    for (int d = 1; d < numDestinations; ++d)
        if (paramOfDestination(d) == local)
            return static_cast<Destination>(d);
    return DstNone;
}

} // namespace polysub
