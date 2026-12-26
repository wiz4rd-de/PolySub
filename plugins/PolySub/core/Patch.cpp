#include "Patch.h"

#include <cassert>

namespace polysub
{

void Patch::set(const std::string& id, double value)
{
    const int i = findParam(id);
    assert(i >= 0);
    sound.positions[static_cast<size_t>(i)] = paramInfo(i).positionOf(value);
}

void Patch::setPosition(const std::string& id, double x)
{
    const int i = findParam(id);
    assert(i >= 0);
    sound.positions[static_cast<size_t>(i)] = x;
}

const std::vector<std::string>& categoryLabels()
{
    static const std::vector<std::string> labels { "Bass", "Lead",  "Pad",  "Strings", "Brass",    "Keys",
                                                   "Pluck", "Organ", "Bell", "Effect",  "Sequence", "Other" };
    return labels;
}

const std::vector<int>& styleParams()
{
    static const std::vector<int> params = []
    {
        std::vector<int> p;
        for (int n = 0; n < 3; ++n)
            p.push_back(lp::osc(n, lp::OscStyle));
        p.push_back(lp::fltStyle);
        for (int n = 0; n < numEnvs; ++n)
            p.push_back(lp::env(n, lp::EnvStyle));
        for (int n = 0; n < numLfos; ++n)
            p.push_back(lp::lfo(n, lp::LfoStyle));
        return p;
    }();
    return params;
}

int commonStyle(const PositionSource& all, int layer)
{
    const int first = all.choice(layerParam(layer, styleParams().front()));
    for (const int local : styleParams())
        if (all.choice(layerParam(layer, local)) != first)
            return -1;
    return first;
}

std::string characterSummary(const EnginePatch& patch)
{
    const auto choice = [&](int i) { return paramInfo(i).indexAt(patch.positions[static_cast<size_t>(i)]); };
    std::vector<int> found;
    const int layers = choice(patchParam(pp::keyMode)) == 0 ? 1 : 2;
    for (int l = 0; l < layers; ++l)
        for (const int local : styleParams())
            if (const int s = choice(layerParam(l, local)); std::find(found.begin(), found.end(), s) == found.end())
                found.push_back(s);
    if (found.size() == 1)
        return "all " + styleLabels()[static_cast<size_t>(found[0])];
    std::string text;
    for (const int s : found)
        text += (text.empty() ? "" : " ") + styleLabels()[static_cast<size_t>(s)];
    return text;
}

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
constexpr double feet16 = 1, feet8 = 2, feet4 = 3;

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
    LayerWriter a { p, "a." };
    a.styles(Style::OB).set("osc1.level", 0.8).set("osc2.level", 0.8).set("osc2.fine", 10);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 1500).set("flt.reso", 0.3).set("flt.envAmt", 3).set("flt.keyTrack", 100);
    a.x("env1.attack", 0.05).x("env1.decay", 0.55).set("env1.sustain", 0.5).x("env1.release", 0.5);
    a.x("env2.attack", 0.02).x("env2.decay", 0.55).x("env2.release", 0.5);
    a.set("amp.spread", 0.6).set("lfo1.wave", 1).set("glide.curve", Linear).set("voice.count", 8);
    return p;
}

Patch m12()
{
    auto p = named("M12 Pure", "Pad");
    LayerWriter a { p, "a." };
    a.styles(Style::M12).set("osc1.level", 0.7).set("osc2.saw", 0).set("osc2.pulse", 1).set("osc2.pw", 0.3);
    a.set("osc2.fine", 4).set("osc2.level", 0.7);
    a.set("flt.mode", ModeLP4).set("flt.cutoff", 900).set("flt.reso", 0.2).set("flt.envAmt", 3);
    a.x("env1.attack", 0.35).x("env1.decay", 0.6).x("env1.release", 0.5).x("env2.attack", 0.3).x("env2.release", 0.5);
    a.set("voice.count", 12);
    a.slot(1, SrcVelocity, DstCutoff, 0.3).slot(2, SrcPressure, DstCutoff, 0.2).slot(3, SrcLfo2, DstOsc2Pw, 0.3);
    a.slot(4, SrcWheel, DstLfo1Rate + 1, 1.0).set("lfo1.amp", 0).x("osc.lfoDepth", 0.4);
    return p;
}

Patch cs()
{
    auto p = named("CS Pure", "Strings");
    p.set("p.keyMode", 1);
    for (const char* scope : { "a.", "b." })
    {
        LayerWriter l { p, scope };
        l.styles(Style::CS).set("osc1.pulse", 1).set("osc1.pw", 0.6).set("osc1.pwmSrc", 2).set("osc1.pwmDepth", 0.3);
        l.x("lfo2.rate", 0.1).set("hpf.mode", 1).set("hpf.cutoff", 80).set("hpf.reso", 0.2).set("hpf.link", 1);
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
    LayerWriter a { p, "a." };
    a.styles(Style::PS).set("osc1.level", 0.8).set("osc2.feet", feet4).set("osc2.level", 0.5);
    a.set("flt.mode", ModeLP2).set("flt.cutoff", 1200).set("flt.reso", 0.4).set("flt.keyTrack", 100);
    a.x("flt.lfoDepth", 0.15).x("env2.attack", 0.2).x("env2.release", 0.35).set("voice.count", 16);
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
} // namespace

const std::vector<Patch>& factoryBank()
{
    static const std::vector<Patch> bank = []
    {
        std::vector<Patch> b { named("Init", "Other"), j8(), j6(), p5(), ob(), m12(), cs(), mm(), p6(), ps() };

        b.push_back(hybrid(j6(), "Juno into OB", "Pad"));
        LayerWriter { b.back(), "a." }
            .set("flt.style", styleValue(Style::OB))
            .set("flt.mode", ModeLP2)
            .set("env1.style", styleValue(Style::CS))
            .set("env2.style", styleValue(Style::CS));

        b.push_back(hybrid(j8(), "Twin DCO", "Keys"));
        LayerWriter { b.back(), "a." }
            .set("osc1.style", styleValue(Style::J6))
            .set("osc2.style", styleValue(Style::J6));

        b.push_back(hybrid(mm(), "Three makers", "Lead"));
        LayerWriter { b.back(), "a." }
            .set("osc1.style", styleValue(Style::J8))
            .set("osc2.style", styleValue(Style::J6))
            .set("osc3.style", styleValue(Style::OB))
            .set("env1.style", styleValue(Style::P5))
            .set("env2.style", styleValue(Style::P5));

        b.push_back(hybrid(mm(), "Moog ensemble", "Strings"));
        LayerWriter { b.back(), "a." }
            .set("osc1.feet", feet8)
            .set("env1.style", styleValue(Style::CS))
            .set("env2.style", styleValue(Style::CS))
            .x("env2.attack", 0.3)
            .x("env2.release", 0.5)
            .set("fx1.type", FxP6Ensemble);

        b.push_back(hybrid(p5(), "Prophet sync delay", "Lead"));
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
        LayerWriter { b.back(), "a." }
            .set("flt.style", styleValue(Style::M12))
            .set("flt.mode", ModeBP2)
            .set("fx1.type", FxJ6Chorus2)
            .x("env2.attack", 0.4)
            .x("env2.release", 0.55);
        return b;
    }();
    return bank;
}

} // namespace polysub
