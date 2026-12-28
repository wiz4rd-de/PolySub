// The factory presets of Appendix A.

#include "Patch.h"

#include <string>
#include <vector>

namespace polysub
{

// ================================================================================================
// Factory bank (Appendix A)
// ================================================================================================

namespace
{
/** Writes one layer of a patch. */
struct LayerWriter
{
    Patch& patch;
    std::string scope; ///< "a." or "b."

    LayerWriter& set(const std::string& id, double v)
    {
        patch.set(scope + id, v);
        return *this;
    }
    LayerWriter& x(const std::string& id, double position)
    {
        patch.setPosition(scope + id, position);
        return *this;
    }
    LayerWriter& styles(Style s)
    {
        forAllStyles(scope == "a." ? 0 : 1, static_cast<int>(s),
                     [this](int i, double p) { patch.sound.positions[static_cast<size_t>(i)] = p; });
        return *this;
    }
    LayerWriter& slot(int n, int source, int destination, double amount)
    {
        const std::string id = "mx0" + std::to_string(n) + ".";
        return set(id + "src", source).set(id + "dst", destination).set(id + "amt", amount).set(id + "curve", 0);
    }
};

enum Curve
{
    Linear,
    Exponential
};
constexpr double feet16 = 1, feet8 = 2, feet4 = 3, feet2 = 4;

Patch named(const char* name, const char* category)
{
    Patch p;
    p.name = name;
    p.category = category;
    p.author = "PolySub";
    return p;
}

Patch j8()
{
    auto p = named("J8 Pure", "Brass");
    p.set("p.volume", 3.5);
    LayerWriter a { p, "a." };
    a.styles(Style::J8).set("osc1.level", 0.7).set("osc2.level", 0.7).set("osc2.fine", 6);
    a.set("flt.mode", ModeLP4).set("flt.cutoff", 800).set("flt.reso", 0.2).set("flt.envAmt", 4).set("flt.keyTrack", 70);
    a.x("env1.attack", 0.25).x("env1.decay", 0.55).set("env1.sustain", 0.4).x("env1.release", 0.45);
    a.x("env2.attack", 0.05).x("env2.decay", 0.5).set("env2.sustain", 0.8).x("env2.release", 0.45);
    a.set("voice.count", 8).set("glide.curve", Exponential);
    return p;
}

Patch j6()
{
    auto p = named("J6 Pure", "Pad");
    p.set("p.volume", -3.5);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.pulse", 1).set("osc1.pw", 0.5).set("osc1.pwmSrc", 1).set("osc1.pwmDepth", 0.4);
    a.set("sub.level", 0.5).set("flt.cutoff", 1200).set("flt.reso", 0.15).set("flt.envAmt", 3).set("flt.keyTrack", 50);
    for (const std::string e : { "env1.", "env2." })
        a.x(e + "attack", 0.1).x(e + "decay", 0.5).set(e + "sustain", 0.6).x(e + "release", 0.4);
    a.x("lfo1.rate", 0.6).x("lfo1.delay", 0.3).set("lfo1.retrig", 1).set("voice.count", 6);
    a.set("fx1.speed", 0.5).set("fx1.depth", 0.5).set("fx1.mix", 1);
    return p;
}

Patch p5()
{
    auto p = named("P5 Pure", "Keys");
    p.set("p.volume", 4);
    LayerWriter a { p, "a." };
    a.styles(Style::P5).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 8);
    a.set("flt.cutoff", 600).set("flt.reso", 0.25).set("flt.envAmt", 4.5).set("flt.keyTrack", 100);
    a.x("env1.decay", 0.5).set("env1.sustain", 0.3).x("env1.release", 0.45);
    a.x("env2.decay", 0.5).set("env2.sustain", 0.8).x("env2.release", 0.45);
    a.set("xmod.src", 0).x("vib.wheel", 0.4).set("voice.count", 5);
    return p;
}

Patch ob()
{
    auto p = named("OB Pure", "Brass");
    p.set("p.volume", -4);
    LayerWriter a { p, "a." };
    a.styles(Style::OB).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 10);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 1500).set("flt.reso", 0.3).set("flt.envAmt", 3).set("flt.keyTrack", 100);
    a.x("env1.attack", 0).x("env1.decay", 0.3985).set("env1.sustain", 0.5).x("env1.release", 0.3518);
    a.x("env2.attack", 0).x("env2.decay", 0.3985).x("env2.release", 0.3518);
    a.set("amp.spread", 0.6).set("lfo1.wave", 1).set("glide.curve", Linear).set("voice.count", 8);
    return p;
}

Patch m12()
{
    auto p = named("M12 Pure", "Pad");
    p.set("p.volume", 1.5);
    LayerWriter a { p, "a." };
    a.styles(Style::M12).set("osc1.level", 0.7).set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.pw", 0.3);
    a.set("osc2.fine", 4).set("osc2.level", 0.7);
    a.set("flt.mode", ModeLP4).set("flt.cutoff", 900).set("flt.reso", 0.2).set("flt.envAmt", 3);
    a.x("env1.attack", 0.3581).x("env1.decay", 0.5209).x("env1.release", 0.4341);
    a.x("env2.attack", 0.3069).x("env2.release", 0.4341).x("lfo1.rate", 0.8186).x("lfo2.rate", 0.8186);
    a.set("voice.count", 12);
    a.slot(1, SrcVelocity, DstCutoff, 0.3).slot(2, SrcPressure, DstCutoff, 0.2).slot(3, SrcLfo2, DstOsc2Pw, 0.3);
    a.slot(4, SrcWheel, DstLfo1Rate + 1, 1.0).set("lfo1.amp", 0).x("osc.lfoDepth", 0.4);
    return p;
}

Patch cs()
{
    auto p = named("CS Pure", "Strings");
    p.set("p.volume", -3);
    p.set("p.keyMode", 1);
    for (const char* scope : { "a.", "b." })
    {
        LayerWriter l { p, scope };
        l.styles(Style::CS).set("osc1.pulse", 1).set("osc1.pw", 0.6).set("osc1.pwmSrc", 2).set("osc1.pwmDepth", 0.3);
        l.x("lfo2.rate", 0.2458).set("hpf.mode", 1);
        l.set("hpf.cutoff", 80).set("hpf.reso", 0.2).set("hpf.link", 1);
        l.set("flt.mode", ModeLP2).set("flt.cutoff", 2000).set("flt.reso", 0.3).set("flt.envAmt", 2.5);
        l.set("flt.velAmt", 1.5).set("env1.init", 0.3).x("env1.attack", 0.3).x("env1.decay", 0.5);
        l.set("env1.sustain", 0.23).x("env1.release", 0.4).x("env2.attack", 0.15).x("env2.decay", 0.5);
        l.set("env2.sustain", 0.8).x("env2.release", 0.5).set("amp.velAmt", 0.6).set("press.cutoff", 1);
        l.set("press.level", 0.3).x("vib.press", 0.3).set("glide.curve", Linear).set("voice.count", 8);
    }
    p.set("b.layer.detune", 8);
    return p;
}

Patch mm()
{
    auto p = named("MM Pure", "Bass");
    p.set("p.volume", 1);
    LayerWriter a { p, "a." };
    a.styles(Style::MM).set("osc1.feet", feet16).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 7);
    a.set("osc3.saw", 0).set("osc3.pulse", 1).set("osc3.level", 0.8).set("osc3.fine", -7);
    a.set("flt.cutoff", 500).set("flt.reso", 0.2).set("flt.envAmt", 4).set("flt.keyTrack", 67);
    a.x("env1.decay", 0.5).set("env1.sustain", 0.3).x("env1.release", 0.4);
    a.x("env2.decay", 0.5).set("env2.sustain", 0.9).x("env2.release", 0.4);
    a.set("xmod.src", 1).set("glide.curve", Linear).set("voice.count", 6);
    return p;
}

Patch p6()
{
    auto p = named("P6 Pure", "Strings");
    p.set("p.volume", 3);
    LayerWriter a { p, "a." };
    a.styles(Style::P6).set("sub.level", 0.4).set("flt.cutoff", 1000).set("flt.reso", 0.2).set("flt.envAmt", 3.5);
    a.set("flt.keyTrack", 100);
    for (const std::string e : { "env1.", "env2." })
        a.x(e + "attack", 0.05).x(e + "decay", 0.5).set(e + "sustain", 0.5).x(e + "release", 0.45);
    a.x("lfo1.delay", 0.3).set("voice.count", 6).set("fx1.speed", 0.5).set("fx1.depth", 0.6).set("fx1.mix", 1);
    return p;
}

Patch ps()
{
    auto p = named("PS Pure", "Organ");
    p.set("p.volume", 1);
    LayerWriter a { p, "a." };
    a.styles(Style::PS).set("osc1.level", 0.8).set("osc2.feet", feet4).set("osc2.level", 0.5);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 1200).set("flt.reso", 0.4).set("flt.keyTrack", 100);
    a.x("flt.lfoDepth", 0.15).x("lfo1.rate", 0.6816).x("env2.attack", 0.2).x("env2.release", 0.35).set("voice.count", 16);
    a.set("voice.assign", 2).set("res.f1", 400).set("res.f2", 1200).set("res.f3", 2800).set("res.mix", 0.5);
    a.set("res.rate", 0.5).set("res.depth", 0.3);
    return p;
}

Patch hybrid(Patch base, const char* name, const char* category)
{
    base.name = name;
    base.category = category;
    return base;
}
constexpr double styleValue(Style s) { return static_cast<double>(s); }

// ---- Sounds that show what PolySub can do beyond the nine originals (Appendix A.11) ----

Patch junoPluck()
{
    auto p = named("Juno pluck", "Pluck");
    p.comment = "Play harder to open the filter.";
    p.set("p.volume", 3);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.pulse", 1).set("sub.level", 0.3);
    a.set("flt.cutoff", 250).set("flt.reso", 0.3).set("flt.envAmt", 4).set("flt.velAmt", 1.5).set("flt.keyTrack", 75);
    a.x("env1.decay", 0.17).set("env1.sustain", 0).x("env1.release", 0.15);
    a.x("env2.decay", 0.27).set("env2.sustain", 0).x("env2.release", 0.17).set("amp.velAmt", 0.6);
    return p;
}

Patch crossModBell()
{
    auto p = named("Cross-mod bell", "Bell");
    p.comment = "Oscillator 2 modulates the pitch of Oscillator 1. The Cross-mod amount changes the metal, and the pitch with it.";
    p.set("p.volume", 4);
    LayerWriter a { p, "a." };
    a.styles(Style::J8).set("osc1.saw", 0).set("osc1.tri", 1).set("osc1.level", 0.8);
    a.set("osc1.semi", -8).set("osc1.fine", -2); // takes back the 8 semitones by which this modulation raises the mean pitch
    a.set("osc2.saw", 0).set("osc2.sine", 1).set("osc2.level", 0.12).set("osc2.feet", feet4).set("osc2.semi", 10);
    a.set("xmod.src", 0).set("xmod.toOsc1", 1).set("xmod.oscAmt", 0.12);
    a.set("flt.cutoff", 1500).set("flt.envAmt", 3).set("flt.velAmt", 1.5).set("flt.keyTrack", 60);
    a.x("env1.decay", 0.72).set("env1.sustain", 0).x("env1.release", 0.7);
    a.x("env2.decay", 0.83).set("env2.sustain", 0).x("env2.release", 0.78).set("amp.velAmt", 0.7);
    a.set("amp.spread", 0.4).set("voice.count", 16);
    return p;
}

Patch polysixArpeggio()
{
    auto p = named("Polysix arpeggio", "Sequence");
    p.comment = "Hold a chord. The arpeggiator and the delay follow the tempo of the host.";
    p.set("p.volume", 6);
    p.set("p.arp.on", 1);
    p.set("p.arp.range", 2);
    p.set("p.arp.gate", 45);
    LayerWriter a { p, "a." };
    a.styles(Style::P6).set("sub.level", 0.5).set("amp.level", 1);
    a.set("flt.cutoff", 350).set("flt.reso", 0.45).set("flt.envAmt", 3.5).set("flt.velAmt", 1).set("flt.keyTrack", 60);
    a.x("env1.decay", 0.57).set("env1.sustain", 0.1).x("env1.release", 0.5);
    a.x("env2.decay", 0.65).set("env2.sustain", 0.4).x("env2.release", 0.55);
    a.set("lfo1.sync", 1).set("lfo1.div", 1).x("flt.lfoDepth", 0.45);
    a.set("fx1.depth", 0.6);
    a.set("dly.on", 1).set("dly.sync", 1).set("dly.feel", 2).set("dly.mix", 0.25);
    return p;
}

Patch ringModDrone()
{
    auto p = named("Ring mod drone", "Effect");
    p.comment = "Hold one or two low keys. Pressure opens the filter.";
    p.set("p.volume", -1);
    p.set("p.keyMode", 1);
    for (const char* scope : { "a.", "b." })
    {
        LayerWriter l { p, scope };
        l.styles(Style::CS).set("osc1.feet", feet16).set("noise.level", 0.12);
        l.set("flt.mode", ModeLP2).set("flt.cutoff", 500).set("flt.reso", 0.6).set("flt.envAmt", 2).set("press.cutoff", 1.5);
        l.x("env1.attack", 0.95).x("env1.decay", 0.9).set("env1.sustain", 0.4).x("env1.release", 0.85);
        l.x("env2.attack", 0.9).x("env2.release", 0.85);
        l.x("lfo1.rate", 0).x("flt.lfoDepth", 0.45);
        l.set("ring.on", 1).set("ring.depth", 0.7).set("ring.speed", 87).set("ring.envDepth", 1.5);
        l.set("ring.attack", 2).set("ring.decay", 5).set("layer.pan", -0.6);
    }
    LayerWriter { p, "b." }.set("ring.speed", 131).set("layer.pan", 0.6).set("layer.detune", 9).set("osc1.feet", feet8);
    return p;
}

Patch soloGlideBass()
{
    auto p = named("Solo glide bass", "Bass");
    p.comment = "One voice. Tied notes glide without a new attack.";
    p.set("p.volume", 6);
    LayerWriter a { p, "a." };
    a.styles(Style::MM).set("osc1.feet", feet16).set("osc1.level", 0.8).set("osc2.feet", feet16).set("osc2.level", 0.7);
    a.set("osc2.fine", 6).set("osc3.feet", feet16).set("osc3.saw", 0).set("osc3.pulse", 1).set("osc3.pw", 0.2);
    a.set("osc3.level", 0.6).set("osc3.fine", -5).set("amp.level", 1);
    a.set("flt.cutoff", 200).set("flt.reso", 0.15).set("flt.envAmt", 4).set("flt.velAmt", 1).set("flt.keyTrack", 67);
    a.x("env1.decay", 0.58).set("env1.sustain", 0.35).x("env1.release", 0.4);
    a.x("env2.decay", 0.6).set("env2.sustain", 0.8).x("env2.release", 0.4);
    a.set("voice.mono", 1).set("voice.legato", 1).set("glide.mode", 2).set("glide.time", 0.09).set("glide.curve", Linear);
    return p;
}

Patch sharedUnisonLead()
{
    auto p = named("Shared unison lead", "Lead");
    p.comment = "One key gets all eight voices, two keys get four each, and so on. The mod wheel adds vibrato.";
    p.set("p.volume", 4);
    LayerWriter a { p, "a." };
    a.styles(Style::J8).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 5).set("amp.level", 1);
    a.set("flt.cutoff", 1300).set("flt.reso", 0.25).set("flt.envAmt", 2.5).set("flt.velAmt", 1).set("flt.keyTrack", 80);
    a.x("env1.attack", 0.1).x("env1.decay", 0.65).set("env1.sustain", 0.4).x("env1.release", 0.5);
    a.x("env2.attack", 0.1).x("env2.decay", 0.6).set("env2.sustain", 0.85).x("env2.release", 0.5);
    a.set("voice.count", 8).set("voice.mono", 3).set("voice.uniDetune", 14).set("amp.spread", 0.7);
    a.set("glide.mode", 1).set("glide.time", 0.06).set("glide.curve", Exponential);
    a.set("dly.on", 1).set("dly.time", 380).set("dly.feedback", 25).set("dly.decay", 0.5).set("dly.mix", 0.15);
    return p;
}

Patch csBrassSwell()
{
    auto p = named("CS brass swell", "Brass");
    p.comment = "Press the keys down after playing: every note gets brighter, louder and adds vibrato on its own.";
    p.set("p.keyMode", 1);
    for (const char* scope : { "a.", "b." })
    {
        LayerWriter l { p, scope };
        l.styles(Style::CS).set("osc1.level", 0.9);
        l.set("flt.mode", ModeLP2).set("flt.cutoff", 450).set("flt.reso", 0.2).set("flt.envAmt", 2.5);
        l.set("flt.velAmt", 1.5).set("flt.keyTrack", 70).set("press.cutoff", 1.8).set("press.level", 0.4);
        l.set("env1.init", 0.2).x("env1.attack", 0.72).x("env1.decay", 0.75).set("env1.sustain", 0.6).x("env1.release", 0.6);
        l.x("env2.attack", 0.55).x("env2.decay", 0.7).set("env2.sustain", 0.85).x("env2.release", 0.6);
        l.set("amp.velAmt", 0.6).x("vib.press", 0.28).set("voice.count", 8);
    }
    LayerWriter { p, "b." }.set("layer.detune", 8).x("env1.attack", 0.8).set("layer.pan", 0.35);
    LayerWriter { p, "a." }.set("layer.pan", -0.35);
    return p;
}

Patch prophetClav()
{
    auto p = named("Prophet clav", "Keys");
    p.comment = "Short and dry. Play harder for more bite.";
    p.set("p.volume", 4.5);
    LayerWriter a { p, "a." };
    a.styles(Style::P5).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.75).set("osc1.level", 0.9);
    a.set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.pw", 0.4).set("osc2.level", 0.8).set("osc2.fine", 4);
    a.set("hpf.cutoff", 120).set("amp.level", 1);
    a.set("flt.cutoff", 700).set("flt.reso", 0.4).set("flt.envAmt", 2.5).set("flt.velAmt", 2).set("flt.keyTrack", 90);
    a.x("env1.decay", 0.4).set("env1.sustain", 0.1).x("env1.release", 0.25);
    a.x("env2.decay", 0.53).set("env2.sustain", 0).x("env2.release", 0.28).set("amp.velAmt", 0.75);
    return p;
}

Patch matrixPhasePad()
{
    auto p = named("Matrix phase pad", "Pad");
    p.comment = "LFO 1 sweeps the phaser filter, and every voice wanders in the stereo field.";
    p.set("p.volume", -2.5);
    LayerWriter a { p, "a." };
    a.styles(Style::M12).set("osc1.level", 0.7).set("osc2.level", 0.7).set("osc2.fine", 7);
    a.set("flt.mode", ModePhaseLP1).set("flt.cutoff", 900).set("flt.reso", 0.5).set("flt.keyTrack", 40);
    a.x("lfo1.rate", 0.25).x("flt.lfoDepth", 0.6);
    a.x("env2.attack", 0.7).x("env2.decay", 0.6).set("env2.sustain", 0.9).x("env2.release", 0.6);
    a.x("lfo2.rate", 0.3).set("lfo2.scope", 0).slot(1, SrcLfo2, DstPan, 0.6).slot(2, SrcPressure, DstCutoff, 0.3);
    a.set("voice.count", 12);
    return p;
}

Patch junoStrings()
{
    auto p = named("Juno strings", "Strings");
    p.comment = "The four-step high-pass takes out the low end. Step 0 brings it back.";
    p.set("p.volume", 2);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.pulse", 1).set("osc1.pwmSrc", 1).set("osc1.pwmDepth", 0.5).set("osc1.level", 0.8);
    a.x("lfo1.rate", 0.2).set("hpf.j6Step", 2);
    a.set("flt.cutoff", 3500).set("flt.reso", 0.05).set("flt.envAmt", 0.8).set("flt.keyTrack", 40);
    for (const std::string e : { "env1.", "env2." })
        a.x(e + "attack", 0.32).x(e + "decay", 0.4).set(e + "sustain", 0.85).x(e + "release", 0.28);
    a.set("voice.count", 12).set("fx1.type", FxJ6Chorus2);
    return p;
}

Patch junoOrgan()
{
    auto p = named("Juno organ", "Organ");
    p.comment = "Chorus I and II together stand in for the rotating speaker. Every note is equally loud.";
    p.set("p.volume", -5);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.level", 0.6).set("sub.level", 0.6);
    a.set("flt.cutoff", 900).set("flt.reso", 0.45).set("flt.envAmt", 1.5).set("flt.keyTrack", 100);
    a.x("env1.decay", 0.08).set("env1.sustain", 0).x("env1.release", 0.05);
    a.set("amp.envMode", 1).set("amp.velAmt", 0).set("voice.count", 16).set("fx1.type", FxJ6Chorus12);
    return p;
}

Patch splitBassAndPad()
{
    auto p = named("Split bass and pad", "Other");
    p.comment = "Below C4 plays the bass (layer B), from C4 upwards the pad (layer A).";
    p.set("p.volume", -2.5);
    p.set("p.keyMode", 2);
    p.set("p.split", 60);
    LayerWriter a { p, "a." }, b { p, "b." };
    a.styles(Style::OB).set("osc1.level", 0.6).set("osc2.level", 0.6).set("osc2.fine", 9);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 1100).set("flt.reso", 0.15).set("flt.envAmt", 1.5).set("flt.keyTrack", 50);
    a.x("env1.attack", 0.6).x("env1.decay", 0.55).set("env1.sustain", 0.6).x("env1.release", 0.5);
    a.x("env2.attack", 0.52).x("env2.decay", 0.5).set("env2.sustain", 0.9).x("env2.release", 0.52);
    a.set("amp.spread", 0.7).set("fx1.type", FxJ6Chorus1);
    b.styles(Style::MM).set("osc1.feet", feet16).set("osc1.level", 0.7).set("osc2.feet", feet16).set("osc2.level", 0.6);
    b.set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.fine", 5);
    b.set("flt.cutoff", 220).set("flt.reso", 0.25).set("flt.envAmt", 3).set("flt.velAmt", 1).set("flt.keyTrack", 67);
    b.x("env1.decay", 0.58).set("env1.sustain", 0.2).x("env1.release", 0.4);
    b.x("env2.decay", 0.7).set("env2.sustain", 0.7).x("env2.release", 0.4);
    return p;
}

// ---- Four sounds per original (Appendix A.12): two typical ones, one in the manner of a well-known sound, one that only
// this original can make ----

Patch j8Strings()
{
    auto p = named("J8 strings", "Strings");
    p.comment = "Two sawtooths behind a gentle high-pass. The mod wheel adds vibrato.";
    p.set("p.volume", 2);
    LayerWriter a { p, "a." };
    a.styles(Style::J8).set("osc1.level", 0.7).set("osc2.level", 0.7).set("osc2.fine", 9).set("hpf.cutoff", 220);
    a.set("flt.cutoff", 2800).set("flt.reso", 0.1).set("flt.envAmt", 1).set("flt.keyTrack", 50);
    a.x("env1.attack", 0.7).x("env1.decay", 0.7).set("env1.sustain", 0.7).x("env1.release", 0.68);
    a.x("env2.attack", 0.66).x("env2.decay", 0.6).set("env2.sustain", 0.9).x("env2.release", 0.68);
    a.x("lfo1.rate", 0.74).x("osc.lfoDepth", 0.15).set("osc1.lfoSw", 0).set("amp.spread", 0.6).set("voice.count", 12);
    return p;
}

Patch j8Keys()
{
    auto p = named("J8 poly keys", "Keys");
    p.comment = "The 12 dB filter mode: brighter and softer at the same time.";
    p.set("p.volume", 3.5);
    LayerWriter a { p, "a." };
    a.styles(Style::J8).set("osc1.level", 0.7).set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.pw", 0.3);
    a.set("osc2.level", 0.6).set("osc2.fine", -5);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 500).set("flt.reso", 0.3).set("flt.envAmt", 3).set("flt.velAmt", 1.2);
    a.set("flt.keyTrack", 70).x("env1.decay", 0.68).set("env1.sustain", 0.1).x("env1.release", 0.55);
    a.x("env2.decay", 0.82).set("env2.sustain", 0.2).x("env2.release", 0.58).set("amp.velAmt", 0.65);
    a.set("voice.count", 12);
    return p;
}

Patch wolfRun()
{
    auto p = named("Wolf run", "Sequence");
    p.comment = "Hold a chord. Thin pulses run over it in sixteenths, in the tempo of the host.";
    p.set("p.volume", 5.5);
    p.set("p.arp.on", 1);
    p.set("p.arp.range", 2);
    p.set("p.arp.gate", 40);
    LayerWriter a { p, "a." };
    a.styles(Style::J8).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.8).set("osc1.level", 1);
    a.set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.pw", 0.7).set("osc2.level", 1).set("osc2.fine", 3);
    a.set("hpf.cutoff", 250).set("amp.level", 1).set("amp.spread", 0.8);
    a.set("flt.cutoff", 900).set("flt.reso", 0.45).set("flt.envAmt", 3).set("flt.velAmt", 1).set("flt.keyTrack", 50);
    a.x("env1.decay", 0.55).set("env1.sustain", 0.1).x("env1.release", 0.45);
    a.x("env2.decay", 0.72).set("env2.sustain", 0.4).x("env2.release", 0.4).set("amp.velAmt", 0.8);
    a.set("dly.on", 1).set("dly.sync", 1).set("dly.note", 2).set("dly.feedback", 40).set("dly.mix", 0.15);
    return p;
}

Patch sixOctaveGrowl()
{
    auto p = named("Six-octave growl", "Effect");
    p.comment = "Cross-modulation at full depth, opened by Envelope 1. Play one low key and wait.";
    p.set("p.volume", 5.5);
    LayerWriter a { p, "a." };
    a.styles(Style::J8).set("osc1.level", 1).set("osc2.saw", 0).set("osc2.tri", 1).set("osc2.feet", feet16);
    a.set("osc2.semi", 5).set("xmod.src", 0).set("xmod.toOsc1", 1).set("xmod.oscAmt", 1).set("xmod.contour", 1);
    a.set("flt.cutoff", 1400).set("flt.reso", 0.5).set("flt.envAmt", 2.5).set("amp.level", 1).set("flt.keyTrack", 60);
    a.x("env1.attack", 0.84).x("env1.decay", 0.9).set("env1.sustain", 0.25).x("env1.release", 0.8);
    a.x("env2.attack", 0.4).x("env2.release", 0.78).set("voice.mono", 3).set("voice.count", 4);
    a.set("voice.uniDetune", 20);
    a.set("amp.spread", 1);
    return p;
}

Patch j6Bass()
{
    auto p = named("J6 bass", "Bass");
    p.comment = "Sawtooth and sub-oscillator, dry.";
    p.set("p.volume", 0.5);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.level", 0.9).set("sub.level", 0.7).set("fx1.type", FxOff);
    a.set("flt.cutoff", 180).set("flt.reso", 0.3).set("flt.envAmt", 4).set("flt.velAmt", 1).set("flt.keyTrack", 50);
    a.x("env1.decay", 0.2).set("env1.sustain", 0.2).x("env1.release", 0.1);
    a.x("env2.decay", 0.35).set("env2.sustain", 0.6).x("env2.release", 0.1).set("voice.count", 6);
    return p;
}

Patch j6Stab()
{
    auto p = named("J6 stab", "Keys");
    p.comment = "Short chords with Chorus I.";
    p.set("p.volume", 3.5);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.pulse", 1).set("osc1.pw", 0.4).set("osc1.level", 0.9).set("sub.level", 0.4);
    a.set("hpf.j6Step", 1).set("flt.cutoff", 600).set("flt.reso", 0.35).set("flt.envAmt", 3).set("flt.velAmt", 1.5);
    a.set("flt.keyTrack", 50).x("env1.decay", 0.24).set("env1.sustain", 0.05).x("env1.release", 0.16);
    a.x("env2.decay", 0.32).set("env2.sustain", 0.25).x("env2.release", 0.16);
    return p;
}

Patch afterHoursPad()
{
    auto p = named("After hours pad", "Pad");
    p.comment = "Warm and quiet at the edges, for slow songs.";
    p.set("p.volume", -5);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pwmSrc", 1).set("osc1.pwmDepth", 0.55);
    a.set("osc1.level", 0.9).set("sub.level", 0.35).x("lfo1.rate", 0.22);
    a.set("flt.cutoff", 750).set("flt.reso", 0.1).set("flt.envAmt", 1).set("flt.velAmt", 0.8).set("flt.keyTrack", 50);
    for (const std::string e : { "env1.", "env2." })
        a.x(e + "attack", 0.23).x(e + "decay", 0.45).set(e + "sustain", 0.75).x(e + "release", 0.3);
    a.set("voice.count", 12);
    return p;
}

Patch subOcean()
{
    auto p = named("Sub ocean", "Pad");
    p.comment = "One steady oscillator, its sub-oscillator and noise. Chorus II makes them wide.";
    p.set("p.volume", -4);
    LayerWriter a { p, "a." };
    a.styles(Style::J6).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.6).set("osc1.level", 0.5);
    a.set("sub.level", 0.9).set("noise.level", 0.12).set("fx1.type", FxJ6Chorus2);
    a.set("flt.cutoff", 500).set("flt.reso", 0.5).set("flt.keyTrack", 60).x("lfo1.rate", 0).x("flt.lfoDepth", 0.45);
    a.x("env2.attack", 0.55).x("env2.decay", 0.5).set("env2.sustain", 0.9).x("env2.release", 0.45);
    a.set("voice.count", 12);
    return p;
}

Patch p5Brass()
{
    auto p = named("P5 brass", "Brass");
    p.comment = "Play harder for a brighter attack.";
    p.set("p.volume", 0.5);
    LayerWriter a { p, "a." };
    a.styles(Style::P5).set("osc1.level", 0.85).set("osc2.level", 0.85).set("osc2.fine", 6);
    a.set("flt.cutoff", 320).set("flt.reso", 0.15).set("flt.envAmt", 3).set("flt.velAmt", 1.5).set("flt.keyTrack", 80);
    a.x("env1.attack", 0.3).x("env1.decay", 0.55).set("env1.sustain", 0.6).x("env1.release", 0.4);
    a.x("env2.attack", 0.2).x("env2.decay", 0.5).set("env2.sustain", 0.85).x("env2.release", 0.4).set("voice.count", 8);
    return p;
}

Patch p5PulsePad()
{
    auto p = named("P5 pulse pad", "Pad");
    p.comment = "Two pulses whose width moves slowly.";
    p.set("p.volume", -4);
    LayerWriter a { p, "a." };
    a.styles(Style::P5).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pwmSrc", 1).set("osc1.pwmDepth", 0.6);
    a.set("osc1.level", 0.8).set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.pw", 0.3).set("osc2.pwmSrc", 2);
    a.set("osc2.pwmDepth", 0.5).set("osc2.level", 0.8).set("osc2.fine", 7).x("lfo1.rate", 0.45).x("lfo2.rate", 0.38);
    a.set("flt.cutoff", 900).set("flt.reso", 0.2).set("flt.envAmt", 1.5).set("flt.keyTrack", 60);
    a.x("env1.attack", 0.5).x("env1.decay", 0.6).set("env1.sustain", 0.6).x("env1.release", 0.55);
    a.x("env2.attack", 0.44).x("env2.release", 0.55).set("voice.count", 10).set("amp.spread", 0.5);
    return p;
}

Patch goGetterSync()
{
    auto p = named("Go-getter sync", "Lead");
    p.comment = "Oscillator 2 in sync, its pitch falls slowly with Envelope 1. One voice; the mod wheel adds vibrato.";
    p.set("p.volume", -5.5);
    LayerWriter a { p, "a." };
    a.styles(Style::P5).set("osc.sync", 1).set("osc1.level", 0).set("osc2.pulse", 1).set("osc2.pw", 0.4);
    a.set("osc2.saw", 0);
    a.set("osc2.level", 1).set("osc2.semi", 9).set("xmod.envAmt", 0.396).set("xmod.toOsc2", 1);
    a.set("flt.cutoff", 9000).set("flt.keyTrack", 50).set("amp.level", 1);
    a.x("env1.decay", 0.74).set("env1.sustain", 0).x("env1.release", 0.74).x("env2.release", 0.22);
    a.set("voice.mono", 1).set("glide.mode", 2).set("glide.time", 0.04);
    return p;
}

Patch polyModClang()
{
    auto p = named("Poly-Mod clang", "Bell");
    p.comment = "Oscillator 2 moves the pitch and pulse width of Oscillator 1 and the filter at once, as far as Envelope 1 lets it.";
    p.set("p.volume", 2);
    LayerWriter a { p, "a." };
    a.styles(Style::P5).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.3).set("osc1.level", 0.9);
    a.set("osc2.saw", 0).set("osc2.tri", 1).set("osc2.feet", feet4).set("osc2.semi", 6).set("osc2.level", 0);
    a.set("xmod.src", 0).set("xmod.oscAmt", 0.35).set("xmod.contour", 1).set("xmod.toOsc1", 1).set("xmod.toPw1", 1);
    a.set("xmod.toFlt", 1).set("flt.cutoff", 1000).set("flt.reso", 0.4).set("flt.envAmt", 2).set("flt.velAmt", 1.5);
    a.set("flt.keyTrack", 80).x("env1.decay", 0.55).set("env1.sustain", 0).x("env1.release", 0.55);
    a.x("env2.decay", 0.76).set("env2.sustain", 0).x("env2.release", 0.62).set("amp.velAmt", 0.7).set("amp.level", 1);
    a.set("voice.count", 10);
    return p;
}

Patch obStrings()
{
    auto p = named("OB strings", "Strings");
    p.comment = "Every voice sits at its own place in the stereo field.";
    p.set("p.volume", 2.5);
    LayerWriter a { p, "a." };
    a.styles(Style::OB).set("osc1.level", 0.7).set("osc2.level", 0.7).set("osc2.fine", 12);
    a.set("flt.mode", ModeLP4).set("flt.cutoff", 2600).set("flt.reso", 0.1).set("flt.envAmt", 1);
    a.set("flt.keyTrack", 60);
    a.x("env1.attack", 0.6).x("env1.decay", 0.5).set("env1.sustain", 0.7).x("env1.release", 0.48);
    a.x("env2.attack", 0.57).x("env2.decay", 0.5).set("env2.sustain", 0.9).x("env2.release", 0.5);
    a.set("hpf.cutoff", 150).set("amp.spread", 1).set("voice.count", 12);
    return p;
}

Patch obBass()
{
    auto p = named("OB bass", "Bass");
    p.comment = "The two-pole filter keeps the low end, even with resonance.";
    p.set("p.volume", -2);
    LayerWriter a { p, "a." };
    a.styles(Style::OB).set("osc1.level", 0.8).set("osc2.feet", feet16).set("osc2.saw", 0);
    a.set("osc2.pulse", 1).set("osc2.level", 0.7).set("osc2.fine", 5);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 170).set("flt.reso", 0.4).set("flt.envAmt", 3.5).set("flt.velAmt", 1);
    a.set("flt.keyTrack", 50).x("env1.decay", 0.42).set("env1.sustain", 0.15).x("env1.release", 0.25);
    a.x("env2.decay", 0.5).set("env2.sustain", 0.7).x("env2.release", 0.22).set("voice.count", 8);
    return p;
}

Patch leapBrass()
{
    auto p = named("Leap brass", "Brass");
    p.comment = "Wide open and straight ahead. Big chords, short notes.";
    p.set("p.volume", -2.5);
    LayerWriter a { p, "a." };
    a.styles(Style::OB).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 14);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 4500).set("flt.reso", 0.1).set("flt.envAmt", 1.5);
    a.set("flt.keyTrack", 50);
    a.x("env1.attack", 0.2).x("env1.decay", 0.42).set("env1.sustain", 0.5).x("env1.release", 0.38);
    a.x("env2.attack", 0.12).x("env2.decay", 0.4).set("env2.sustain", 0.9).x("env2.release", 0.38);
    a.set("amp.spread", 0.8).set("voice.variation", 70);
    return p;
}

Patch twoPoleBloom()
{
    auto p = named("Two-pole bloom", "Pad");
    p.comment = "The resonance of the two-pole filter lifts one overtone after the other. Hold the chord.";
    p.set("p.volume", -6);
    LayerWriter a { p, "a." };
    a.styles(Style::OB).set("osc1.level", 0.6).set("osc2.level", 0.6).set("osc2.fine", 8);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 250).set("flt.reso", 0.78).set("flt.envAmt", 3.5);
    a.set("flt.keyTrack", 60);
    a.x("env1.attack", 0.76).x("env1.decay", 0.65).set("env1.sustain", 0.15).x("env1.release", 0.6);
    a.x("env2.attack", 0.5).x("env2.release", 0.58).set("env1.keyFollow", 0.6).set("amp.spread", 1);
    a.set("voice.count", 10);
    return p;
}

Patch m12GlassKeys()
{
    auto p = named("M12 glass keys", "Keys");
    p.comment = "Triangle and a high pulse. Velocity decides how much glass there is.";
    p.set("p.volume", 0);
    LayerWriter a { p, "a." };
    a.styles(Style::M12).set("osc1.saw", 0).set("osc1.tri", 1).set("osc1.level", 0.7);
    a.set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.pw", 0.5).set("osc2.feet", feet2).set("osc2.fine", 4);
    a.set("osc2.level", 0);
    a.slot(1, SrcEnv1 + 2, DstOsc2Level, 0.35).slot(2, SrcVelocity, DstCutoff, 0.35);
    a.slot(3, SrcVelocity, DstEnv1Delay + 14, 0.7);
    a.set("env3.amp", 0.3).x("env3.decay", 0.53).set("env3.sustain", 0).x("env3.release", 0.5);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 1200).set("flt.envAmt", 1.5).set("flt.keyTrack", 70);
    a.x("env1.decay", 0.6).set("env1.sustain", 0).x("env1.release", 0.5);
    a.x("env2.decay", 0.72).set("env2.sustain", 0).x("env2.release", 0.52).set("amp.velAmt", 0.6);
    a.set("amp.spread", 0.5);
    a.set("voice.count", 12);
    return p;
}

Patch m12Brass()
{
    auto p = named("M12 brass", "Brass");
    p.comment = "Every note swells into its own vibrato, which Ramp 1 fades in.";
    p.set("p.volume", 0);
    LayerWriter a { p, "a." };
    a.styles(Style::M12).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 6);
    a.set("flt.mode", ModeLP3).set("flt.cutoff", 380).set("flt.reso", 0.2).set("flt.envAmt", 3).set("flt.keyTrack", 60);
    a.x("env1.attack", 0.48).x("env1.decay", 0.55).set("env1.sustain", 0.65).x("env1.release", 0.45);
    a.x("env2.attack", 0.36).x("env2.release", 0.45).slot(1, SrcVelocity, DstCutoff, 0.3);
    a.set("lfo1.scope", 0).x("lfo1.rate", 0.77).set("lfo1.amp", 0).x("osc.lfoDepth", 0.2).set("ramp1.time", 1.5);
    a.slot(2, SrcRamp1, DstLfo1Rate + 1, 1).set("voice.count", 12);
    return p;
}

Patch expandingStack()
{
    auto p = named("Expanding stack", "Lead");
    p.comment = "Unison: six voices with two sawtooths each on every key. One note at a time.";
    p.set("p.volume", 1.5);
    LayerWriter a { p, "a." };
    a.styles(Style::M12).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 11).set("amp.level", 1);
    a.set("flt.mode", ModeLP4).set("flt.cutoff", 1500).set("flt.reso", 0.25).set("flt.envAmt", 2);
    a.set("flt.keyTrack", 70);
    a.x("env1.decay", 0.62).set("env1.sustain", 0.45).x("env1.release", 0.5).x("env2.release", 0.48);
    a.x("lfo1.rate", 0.2).x("flt.lfoDepth", 0.4).slot(1, SrcWheel, DstCutoff, 0.4).x("vib.wheel", 0);
    a.set("voice.mono", 2).set("voice.uniVoices", 6).set("voice.uniDetune", 22).set("amp.spread", 1);
    a.set("voice.count", 12);
    a.set("dly.on", 1).set("dly.sync", 1).set("dly.feel", 2).set("dly.feedback", 40).set("dly.mix", 0.2);
    return p;
}

Patch modulationMaze()
{
    auto p = named("Modulation maze", "Effect");
    p.comment = "Ten connections in the matrix: chance moves filter, pan and pulse width of every voice on its own.";
    p.set("p.volume", -2);
    LayerWriter a { p, "a." };
    a.styles(Style::M12).set("osc1.level", 0.45).set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.level", 0.45);
    a.set("osc2.fine", 8);
    a.set("flt.mode", ModeHP2LP1).set("flt.cutoff", 700).set("flt.reso", 0.6).set("flt.keyTrack", 40);
    a.set("amp.level", 1);
    a.set("lfo1.wave", 5).set("lfo1.scope", 0).set("lfo1.sync", 1).set("lfo1.div", 14);
    a.set("lfo2.wave", 5).set("lfo2.scope", 0).set("lfo2.sync", 1).set("lfo2.div", 11).set("lfo2.lag", 1);
    a.set("lfo3.scope", 0).x("lfo3.rate", 0.3).x("env2.attack", 0.4).x("env2.release", 0.52);
    a.x("env3.attack", 0.85).set("env3.sustain", 1).set("ramp1.time", 4);
    a.slot(1, SrcLfo1, DstCutoff, 0.35).slot(2, SrcLfo2, DstPan, 0.9).slot(3, SrcLfo2 + 1, DstOsc2Pw, 0.8);
    a.slot(4, SrcLfo2, DstResonance, 0.2).slot(5, SrcRamp1, DstLfo1Rate + 1, 0.5).set("lfo1.amp", 0.5);
    a.slot(6, SrcLfo1, DstAmp, 0.5).slot(7, SrcEnv1 + 2, DstCutoff, 0.2).slot(8, SrcVelocity, DstCutoff, 0.2);
    a.slot(9, SrcLfo2 + 1, DstLfo1Rate + 2, 0.1);
    a.set("mx10.src", SrcPressure).set("mx10.dst", DstCutoff).set("mx10.amt", 0.4).set("mx10.curve", 0);
    a.set("voice.count", 12);
    return p;
}

Patch csFlute()
{
    auto p = named("CS flute", "Lead");
    p.comment = "The sine behind the filter carries the tone, noise gives the breath. Pressure adds vibrato.";
    p.set("p.volume", 0.5);
    LayerWriter a { p, "a." };
    a.styles(Style::CS).set("fx1.type", FxOff).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.2);
    a.set("osc1.level", 0.35).set("amp.sine", 0.8).set("noise.level", 0.25);
    a.set("hpf.mode", 1).set("hpf.cutoff", 500).set("flt.mode", ModeLP2).set("flt.cutoff", 1100).set("flt.reso", 0.3);
    a.set("flt.envAmt", 1).set("flt.keyTrack", 90).set("env1.init", 0.3).x("env1.attack", 0.6).x("env1.decay", 0.5);
    a.set("env1.sustain", 0.4).x("env2.attack", 0.65).x("env2.decay", 0.6).set("env2.sustain", 0.85);
    a.x("env2.release", 0.5);
    a.set("press.cutoff", 1).set("press.level", 0.3).x("vib.press", 0.33).set("vib.rate", 5).set("voice.count", 8);
    return p;
}

Patch csFunkyKeys()
{
    auto p = named("CS funky keys", "Keys");
    p.comment = "Both filters snap shut together. The harder you play, the more they quack.";
    p.set("p.volume", 0);
    LayerWriter a { p, "a." };
    a.styles(Style::CS).set("fx1.type", FxOff).set("osc1.pulse", 1).set("osc1.pw", 0.5).set("osc1.level", 0.9);
    a.set("hpf.mode", 1).set("hpf.cutoff", 110).set("hpf.reso", 0.5).set("hpf.link", 1).set("flt.mode", ModeLP2);
    a.set("flt.cutoff", 500).set("flt.reso", 0.8).set("flt.envAmt", 2).set("flt.velAmt", 1.5).set("flt.keyTrack", 50);
    a.x("env1.attack", 0.3).x("env1.decay", 0.42).set("env1.sustain", 0).x("env1.release", 0.4);
    a.x("env2.decay", 0.6).set("env2.sustain", 0.2).x("env2.release", 0.32).set("amp.velAmt", 0.7).set("amp.level", 1);
    return p;
}

Patch neonRainBrass()
{
    auto p = named("Neon rain brass", "Brass");
    p.comment = "Slow, lonely and grand. Hold the notes, and lean into the keys. It loves a reverb behind it.";
    p.set("p.volume", -1.5);
    p.set("p.keyMode", 1);
    for (const char* scope : { "a.", "b." })
    {
        LayerWriter l { p, scope };
        l.styles(Style::CS).set("osc1.pulse", 1).set("osc1.pwmSrc", 2).set("osc1.pwmDepth", 0.5).x("lfo2.rate", 0.12);
        l.set("osc1.level", 0.9).set("flt.mode", ModeLP2).set("flt.cutoff", 480).set("flt.reso", 0.25);
        l.set("flt.envAmt", 2.5);
        l.set("flt.velAmt", 1).set("flt.keyTrack", 60).set("press.cutoff", 1.5).set("press.level", 0.3);
        l.x("vib.press", 0.25);
        l.set("env1.init", 0.3).x("env1.attack", 0.94).x("env1.decay", 0.97).set("env1.sustain", 0.4);
        l.x("env1.release", 0.9);
        l.x("env2.attack", 0.8).x("env2.decay", 0.76).set("env2.sustain", 0.6).x("env2.release", 0.75);
        l.set("amp.velAmt", 0.5);
    }
    LayerWriter { p, "b." }.set("osc1.feet", feet4).set("layer.detune", -6).set("layer.level", 0.55);
    return p;
}

Patch pressureChoir()
{
    auto p = named("Pressure choir", "Pad");
    p.comment = "Needs polyphonic pressure to shine: each finger opens its own voice from a hum to an ah.";
    p.set("p.volume", -5);
    p.set("p.keyMode", 1);
    for (const char* scope : { "a.", "b." })
    {
        LayerWriter l { p, scope };
        l.styles(Style::CS).set("osc1.pulse", 1).set("osc1.pw", 0.6).set("osc1.level", 0.9);
        l.set("hpf.mode", 1).set("hpf.cutoff", 300).set("hpf.reso", 0.5).set("flt.mode", ModeLP2);
        l.set("flt.cutoff", 550);
        l.set("flt.reso", 0.7).set("flt.keyTrack", 25).set("press.cutoff", 1.6).set("press.level", 0.8);
        l.x("vib.press", 0.3);
        l.x("env2.attack", 0.92).x("env2.release", 0.86).set("vib.rate", 4.8).set("amp.level", 1);
    }
    LayerWriter { p, "a." }.set("layer.pan", -0.4);
    LayerWriter { p, "b." }.set("hpf.cutoff", 700).set("flt.cutoff", 1050).set("layer.detune", 10).set("layer.pan", 0.4);
    return p;
}

Patch mmStrings()
{
    auto p = named("MM strings", "Strings");
    p.comment = "Three detuned sawtooths, one of them an octave higher.";
    p.set("p.volume", -2);
    LayerWriter a { p, "a." };
    a.styles(Style::MM).set("osc1.level", 0.6).set("osc2.level", 0.6).set("osc2.fine", 8).set("osc3.feet", feet4);
    a.set("osc3.level", 0.35).set("osc3.fine", -6).set("hpf.cutoff", 120);
    a.set("flt.cutoff", 2200).set("flt.reso", 0.05).set("flt.envAmt", 1).set("flt.keyTrack", 50);
    a.x("env1.attack", 0.68).x("env1.decay", 0.6).set("env1.sustain", 0.7).x("env1.release", 0.62);
    a.x("env2.attack", 0.65).x("env2.decay", 0.6).set("env2.sustain", 0.9).x("env2.release", 0.62);
    a.set("voice.count", 10).set("amp.spread", 0.6).set("amp.level", 1);
    return p;
}

Patch mmBrass()
{
    auto p = named("MM brass", "Brass");
    p.comment = "Heavy section with the third oscillator an octave down.";
    p.set("p.volume", -1.5);
    LayerWriter a { p, "a." };
    a.styles(Style::MM).set("osc1.level", 0.7).set("osc2.level", 0.7).set("osc2.fine", 6).set("osc3.feet", feet16);
    a.set("osc3.level", 0.5).set("osc3.fine", -4).set("amp.level", 1);
    a.set("flt.cutoff", 350).set("flt.reso", 0.1).set("flt.envAmt", 3.5).set("flt.velAmt", 1).set("flt.keyTrack", 67);
    a.x("env1.attack", 0.4).x("env1.decay", 0.6).set("env1.sustain", 0.55).x("env1.release", 0.5);
    a.x("env2.attack", 0.28).x("env2.decay", 0.6).set("env2.sustain", 0.85).x("env2.release", 0.5);
    a.set("voice.count", 8);
    return p;
}

Patch pastelNight()
{
    auto p = named("Pastel night", "Lead");
    p.comment = "A singing lead with an echo. One voice; tied notes glide, the mod wheel adds vibrato.";
    p.set("p.volume", 0);
    LayerWriter a { p, "a." };
    a.styles(Style::MM).set("osc1.level", 1).set("osc2.level", 1).set("osc2.fine", 7).set("osc3.saw", 0);
    a.set("osc3.pulse", 1).set("osc3.pw", 0.3).set("osc3.level", 0.7).set("osc3.fine", -6).set("amp.level", 1);
    a.set("flt.cutoff", 1400).set("flt.reso", 0.2).set("flt.envAmt", 2).set("flt.velAmt", 1).set("flt.keyTrack", 80);
    a.x("env1.attack", 0.15).x("env1.decay", 0.65).set("env1.sustain", 0.5).x("env1.release", 0.45);
    a.x("env2.attack", 0.15).x("env2.release", 0.5).set("voice.mono", 1).set("voice.legato", 1).set("glide.mode", 2);
    a.set("glide.time", 0.07).set("glide.curve", Linear);
    a.set("dly.on", 1).set("dly.sync", 1).set("dly.feel", 2).set("dly.feedback", 35).set("dly.decay", 0.5);
    a.set("dly.mix", 0.25);
    return p;
}

Patch tripleOverdrive()
{
    auto p = named("Triple overdrive", "Bass");
    p.comment = "All three oscillators with two waveforms at full level: the mixer clips and the filter growls.";
    p.set("p.volume", 2);
    LayerWriter a { p, "a." };
    a.styles(Style::MM).set("amp.level", 1).set("osc2.fine", 5).set("osc3.fine", -7);
    for (const std::string o : { "osc1.", "osc2.", "osc3." })
        a.set(o + "pulse", 1).set(o + "pw", 0.25).set(o + "level", 1);
    a.set("osc3.feet", feet16).set("flt.cutoff", 260).set("flt.reso", 0.5).set("flt.envAmt", 3.5);
    a.set("flt.keyTrack", 67);
    a.x("env1.decay", 0.62).set("env1.sustain", 0.3).x("env1.release", 0.4).x("env2.release", 0.38);
    a.set("voice.mono", 2).set("voice.uniVoices", 3).set("voice.uniDetune", 6);
    return p;
}

Patch p6Brass()
{
    auto p = named("P6 brass", "Brass");
    p.comment = "One oscillator and the chorus are enough.";
    p.set("p.volume", 3.5);
    LayerWriter a { p, "a." };
    a.styles(Style::P6).set("fx1.type", FxP6Chorus).set("fx1.depth", 0.5).set("osc1.level", 1).set("sub.level", 0.25);
    a.set("flt.cutoff", 380).set("flt.reso", 0.2).set("flt.envAmt", 3).set("flt.velAmt", 1).set("flt.keyTrack", 70);
    for (const std::string e : { "env1.", "env2." })
        a.x(e + "attack", 0.42).x(e + "decay", 0.58).set(e + "sustain", 0.65).x(e + "release", 0.52);
    a.set("voice.count", 8);
    return p;
}

Patch p6PhaserKeys()
{
    auto p = named("P6 phaser keys", "Keys");
    p.comment = "Pulse width and phaser move at different speeds.";
    p.set("p.volume", -2.5);
    LayerWriter a { p, "a." };
    a.styles(Style::P6).set("fx1.type", FxP6Phase).set("fx1.speed", 0.35).set("fx1.depth", 0.7);
    a.set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.2).set("osc1.pwmSrc", 1).set("osc1.pwmDepth", 0.4);
    a.x("lfo1.rate", 0.45).set("osc1.level", 1).set("sub.level", 0.2).set("amp.level", 0.9);
    a.set("flt.cutoff", 900).set("flt.reso", 0.25).set("flt.envAmt", 2.2).set("flt.velAmt", 1.2);
    a.set("flt.keyTrack", 70);
    a.x("env1.decay", 0.65).set("env1.sustain", 0.1).x("env1.release", 0.55);
    a.x("env2.decay", 0.78).set("env2.sustain", 0.25).x("env2.release", 0.55).set("amp.velAmt", 0.6);
    a.set("voice.count", 8);
    return p;
}

Patch thymeStab()
{
    auto p = named("Thyme stab", "Pluck");
    p.comment = "Short chords for the dance floor, with an echo in tempo.";
    p.set("p.volume", 5);
    LayerWriter a { p, "a." };
    a.styles(Style::P6).set("fx1.type", FxP6Chorus).set("fx1.depth", 0.4).set("osc1.level", 1).set("sub.level", 0.35);
    a.set("amp.level", 1).set("flt.cutoff", 450).set("flt.reso", 0.5).set("flt.envAmt", 4).set("flt.velAmt", 1);
    a.set("flt.keyTrack", 50).x("env1.decay", 0.6).set("env1.sustain", 0).x("env1.release", 0.5);
    a.x("env2.decay", 0.74).set("env2.sustain", 0.1).x("env2.release", 0.52).set("voice.count", 8);
    a.set("dly.on", 1).set("dly.sync", 1).set("dly.feel", 2).set("dly.feedback", 45).set("dly.decay", 0.5);
    a.set("dly.mix", 0.25);
    return p;
}

Patch oneOscillatorOrchestra()
{
    auto p = named("One-oscillator orchestra", "Strings");
    p.comment = "The ensemble turns a single oscillator into a string section. Turn the macro Effect down to hear what is left.";
    p.set("p.volume", -1);
    LayerWriter a { p, "a." };
    a.styles(Style::P6).set("fx1.speed", 0.6).set("fx1.depth", 0.9).set("osc1.level", 1).set("sub.level", 0.2);
    a.set("sub.oct", 1);
    a.set("hpf.cutoff", 160).set("flt.cutoff", 2600).set("flt.reso", 0.05).set("flt.envAmt", 0.8);
    a.set("flt.keyTrack", 50);
    for (const std::string e : { "env1.", "env2." })
        a.x(e + "attack", 0.62).x(e + "decay", 0.65).set(e + "sustain", 0.85).x(e + "release", 0.68);
    a.set("voice.count", 12);
    return p;
}

Patch psStrings()
{
    auto p = named("PS strings", "Strings");
    p.comment = "Three octaves from the same twelve oscillators, for big chords with both hands.";
    p.set("p.volume", 1.5);
    LayerWriter a { p, "a." };
    a.styles(Style::PS).set("osc1.level", 0.6).set("osc2.feet", feet4).set("osc2.level", 0.35).set("osc3.feet", feet16);
    a.set("osc3.level", 0.25).set("hpf.cutoff", 130).set("flt.mode", ModeLP2).set("flt.cutoff", 1800);
    a.set("flt.reso", 0.1);
    a.set("flt.keyTrack", 50).x("env2.attack", 0.74).x("env2.decay", 0.5).set("env2.sustain", 0.9);
    a.x("env2.release", 0.62);
    a.set("voice.count", 16).set("voice.assign", 2).set("res.f1", 500).set("res.f2", 1500).set("res.f3", 3500);
    a.set("res.mix", 0.3).set("res.rate", 0.25).set("res.depth", 0.4);
    return p;
}

Patch psKeys()
{
    auto p = named("PS wooden keys", "Keys");
    p.comment = "The resonators stand still here and act like the body of an instrument.";
    p.set("p.volume", 3.5);
    LayerWriter a { p, "a." };
    a.styles(Style::PS).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.4).set("osc1.level", 0.8);
    a.set("osc2.saw", 0).set("osc2.tri", 1).set("osc2.feet", feet4).set("osc2.level", 0.4).set("flt.mode", ModeLP2);
    a.set("flt.cutoff", 600).set("flt.reso", 0.2).set("flt.envAmt", 2.5).set("flt.velAmt", 1.2).set("flt.keyTrack", 70);
    a.x("env1.decay", 0.6).set("env1.sustain", 0).x("env1.release", 0.45);
    a.x("env2.decay", 0.76).set("env2.sustain", 0.1).x("env2.release", 0.48).set("amp.velAmt", 0.65);
    a.set("voice.count", 16);
    a.set("res.f1", 280).set("res.f2", 850).set("res.f3", 2200).set("res.mix", 0.6).set("res.depth", 0);
    return p;
}

Patch tokyoSparks()
{
    auto p = named("Tokyo sparks", "Pluck");
    p.comment = "Small bright strikes with a colourful tail. Fast runs suit it.";
    p.set("p.volume", 4.5);
    LayerWriter a { p, "a." };
    a.styles(Style::PS).set("osc1.saw", 0).set("osc1.pulse", 1).set("osc1.pw", 0.7).set("osc1.level", 0.75);
    a.set("osc2.saw", 0).set("osc2.tri", 1).set("osc2.feet", feet2).set("osc2.level", 0.5).set("flt.mode", ModeLP2);
    a.set("flt.cutoff", 1200).set("flt.reso", 0.4).set("flt.envAmt", 3).set("flt.velAmt", 1).set("flt.keyTrack", 80);
    a.x("env1.decay", 0.52).set("env1.sustain", 0).x("env1.release", 0.42);
    a.x("env2.decay", 0.72).set("env2.sustain", 0).x("env2.release", 0.56).set("amp.velAmt", 0.65);
    a.set("voice.count", 16);
    a.set("res.f1", 700).set("res.f2", 1900).set("res.f3", 4200).set("res.mix", 0.7).set("res.rate", 2.5);
    a.set("res.depth", 0.5);
    return p;
}

Patch speakingResonators()
{
    auto p = named("Speaking resonators", "Pad");
    p.comment = "Three moving resonators form vowels, as if the chord were trying to talk.";
    p.set("p.volume", 3);
    LayerWriter a { p, "a." };
    a.styles(Style::PS).set("osc1.pulse", 1).set("osc1.pw", 0.7).set("osc1.level", 0.6).set("osc2.level", 0.5);
    a.set("osc2.fine", 6).set("flt.mode", ModeLP2).set("flt.cutoff", 3500).set("flt.reso", 0.1).set("flt.keyTrack", 40);
    a.x("env2.attack", 0.68).x("env2.release", 0.62).set("voice.count", 16).set("voice.assign", 2);
    a.set("res.f1", 560).set("res.f2", 1250).set("res.f3", 2700).set("res.mix", 1).set("res.rate", 0.4);
    a.set("res.depth", 0.9);
    return p;
}

/** The full load of SPEC.md §9.1 in the character that needs the most, a little quieter and with a long release. */
Patch stressTest()
{
    Patch p = named("CPU stress test", "Effect");
    p.comment = "All 32 voices with everything switched on. Turn on Hold in the Play view and play 16 different notes.";
    p.set("p.keyMode", 1);
    p.set("p.volume", -12);
    for (const char* scope : { "a.", "b." })
    {
        LayerWriter w { p, scope };
        for (const auto* id : { "osc1.", "osc2.", "osc3.", "flt.", "env1.", "env2.", "env3.", "env4.", "env5.", "lfo1.",
                                "lfo2.", "lfo3.", "lfo4.", "lfo5." })
            w.set(id + std::string("style"), styleValue(Style::P6));
        for (const std::string o : { "osc1.", "osc2.", "osc3." })
            w.set(o + "saw", 1).set(o + "pulse", 1).set(o + "level", 1).set(o + "pwmSrc", 2).set(o + "pwmDepth", 0.5);
        w.set("osc2.fine", 7).set("osc3.fine", -7).set("osc.sync", 1).set("sub.level", 1).set("noise.level", 0.15);
        w.set("xmod.src", 1).set("xmod.oscAmt", 0.3).set("xmod.toOsc1", 1).set("xmod.toFlt", 1);
        w.set("hpf.mode", 1).set("hpf.link", 1);
        w.set("flt.mode", ModeLP4).set("flt.reso", 0.5).set("flt.cutoff", 2000);
        w.set("env2.sustain", 1).x("env2.release", 1);
        for (const std::string lfo : { "lfo1.", "lfo2.", "lfo3.", "lfo4.", "lfo5." })
            w.set(lfo + "scope", 0);
        // Every envelope and every LFO is the source of two slots.
        static constexpr int targets[10] = { DstCutoff,    DstOsc1Pw, DstOsc2Pw, DstPan,        DstResonance,
                                             DstOsc3Level, DstAmp,    DstHpf,    DstNoiseLevel, DstOsc3Pitch };
        for (int n = 0; n < numSlots; ++n)
        {
            const std::string id = "mx" + std::string(n < 9 ? "0" : "") + std::to_string(n + 1) + ".";
            w.set(id + "src", SrcEnv1 + n % 10).set(id + "dst", targets[(n + n / 10) % 10]);
            w.set(id + "amt", n % 2 == 0 ? 0.1 : -0.1).set(id + "curve", n % 4);
        }
        w.set("voice.count", 16).set("ring.on", 1).set("ring.depth", 0.1).set("res.on", 1).set("res.mix", 0.2);
        w.set("fx1.type", FxP6Ensemble).set("fx2.type", FxJ6Chorus1).set("dly.on", 1).set("dly.mix", 0.15);
    }
    return p;
}
} // namespace

const std::vector<Patch>& factoryBank()
{
    static const std::vector<Patch> bank = []
    {
        std::vector<Patch> b { named("Init", "Other"), j8(), j6(), p5(), ob(), m12(), cs(), mm(), p6(), ps() };

        b.push_back(hybrid(j6(), "Juno into OB", "Pad"));
        b.back().set("p.volume", -2.5);
        LayerWriter { b.back(), "a." }
            .set("flt.style", styleValue(Style::OB))
            .set("flt.mode", ModeLP2)
            .set("env1.style", styleValue(Style::CS))
            .set("env2.style", styleValue(Style::CS));

        b.push_back(hybrid(j8(), "Twin DCO", "Keys"));
        b.back().set("p.volume", 3.5);
        LayerWriter { b.back(), "a." }
            .set("osc1.style", styleValue(Style::J6))
            .set("osc2.style", styleValue(Style::J6));

        b.push_back(hybrid(mm(), "Three makers", "Lead"));
        b.back().set("p.volume", 1.5);
        LayerWriter { b.back(), "a." }
            .set("osc1.style", styleValue(Style::J8))
            .set("osc2.style", styleValue(Style::J6))
            .set("osc3.style", styleValue(Style::OB))
            .set("env1.style", styleValue(Style::P5))
            .set("env2.style", styleValue(Style::P5));

        b.push_back(hybrid(mm(), "Moog ensemble", "Strings"));
        b.back().set("p.volume", -1);
        LayerWriter { b.back(), "a." }
            .set("osc1.feet", feet8)
            .set("env1.style", styleValue(Style::CS))
            .set("env2.style", styleValue(Style::CS))
            .x("env2.attack", 0.3)
            .x("env2.release", 0.5)
            .set("fx1.type", FxP6Ensemble)
            .set("fx1.speed", 0.5);

        b.push_back(hybrid(p5(), "Prophet sync delay", "Lead"));
        b.back().set("p.volume", 1);
        LayerWriter { b.back(), "a." }
            .set("osc.sync", 1)
            .set("osc2.semi", 7)
            .set("xmod.envAmt", 0.4)
            .set("xmod.toOsc2", 1)
            .set("dly.on", 1)
            .set("dly.sync", 1)
            .set("dly.note", 1)
            .set("dly.feel", 2)
            .set("dly.feedback", 40)
            .set("dly.decay", 0.5)
            .set("dly.mix", 0.3);

        b.push_back(hybrid(ps(), "PS resonator pad", "Pad"));
        b.back().set("p.volume", 2.5);
        LayerWriter { b.back(), "a." }
            .set("flt.style", styleValue(Style::M12))
            .set("flt.mode", ModeBP2)
            .set("fx1.type", FxJ6Chorus2)
            .set("amp.level", 0.28)
            .x("env2.attack", 0.4)
            .x("env2.release", 0.55);

        for (auto* sound : { junoPluck, crossModBell, polysixArpeggio, ringModDrone, soloGlideBass, sharedUnisonLead,
                             csBrassSwell, prophetClav, matrixPhasePad, junoStrings, junoOrgan, splitBassAndPad })
            b.push_back(sound());
        for (auto* sound : { j8Strings, j8Keys, wolfRun, sixOctaveGrowl, j6Bass, j6Stab, afterHoursPad, subOcean, p5Brass,
                             p5PulsePad, goGetterSync, polyModClang, obStrings, obBass, leapBrass, twoPoleBloom,
                             m12GlassKeys, m12Brass, expandingStack, modulationMaze, csFlute, csFunkyKeys, neonRainBrass,
                             pressureChoir, mmStrings, mmBrass, pastelNight, tripleOverdrive, p6Brass, p6PhaserKeys,
                             thymeStab, oneOscillatorOrchestra, psStrings, psKeys, tokyoSparks, speakingResonators })
            b.push_back(sound());

        b.push_back(stressTest());
        return b;
    }();
    return bank;
}

} // namespace polysub
