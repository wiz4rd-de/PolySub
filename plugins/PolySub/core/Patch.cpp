#include "Patch.h"

#include "Json.h"
#include "Upgrade.h"

#include <algorithm>
#include <cassert>
#include <cctype>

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
// Texts and files (§4.4, §4.5)
// ================================================================================================

std::string cleanText(std::string_view text, int maxLength)
{
    std::string s;
    for (const char c : text)
        s += static_cast<unsigned char>(c) < 0x20 || c == 0x7f ? ' ' : c;
    s.erase(0, std::min(s.find_first_not_of(' '), s.size()));
    size_t end = 0;
    for (int n = 0; end < s.size(); ++end)
        if ((static_cast<unsigned char>(s[end]) & 0xc0) != 0x80 && n++ == maxLength)
            break;
    s.erase(end);
    s.erase(s.find_last_not_of(' ') + 1);
    return s;
}

Chord makeChord(std::vector<int> offsets)
{
    offsets.push_back(0);
    std::erase_if(offsets, [](int o) { return o < 0 || o > 24; });
    std::sort(offsets.begin(), offsets.end());
    offsets.erase(std::unique(offsets.begin(), offsets.end()), offsets.end());
    offsets.resize(std::min<size_t>(offsets.size(), 8));
    Chord c;
    c.size = static_cast<int>(offsets.size());
    for (size_t i = 0; i < offsets.size(); ++i)
        c.offsets[i] = static_cast<std::int8_t>(offsets[i]);
    return c;
}

std::string writePreset(const Patch& patch)
{
    std::string s = "{\n  \"format\": \"polysub-patch\",\n  \"version\": " + std::to_string(formatVersion) + ",\n  \"meta\": {";
    s += "\"name\": " + jsonString(patch.name) + ", \"category\": " + jsonString(patch.category)
         + ", \"author\": " + jsonString(patch.author) + ", \"comment\": " + jsonString(patch.comment)
         + "},\n  \"params\": {";
    for (int i = 0; i < numParams; ++i)
    {
        const auto& info = paramInfo(i);
        const double x = patch.sound.positions[static_cast<size_t>(i)];
        s += (i == 0 ? "\n    " : ",\n    ") + jsonString(info.id) + ": ";
        if (info.law == Law::Choice)
            s += jsonString((*info.labels)[static_cast<size_t>(info.indexAt(x))]);
        else if (info.law == Law::Switch)
            s += info.indexAt(x) != 0 ? "true" : "false";
        else
        {
            const double v = info.valueAt(x);
            auto text = jsonNumber(v);
            // Next to the start of a power law nine digits do not hold the position.
            for (int digits = 12; digits <= 17; digits += 5)
                if (std::abs(info.positionOf(parseJson(text)->number) - x) > 2.0e-7)
                    text = jsonNumber(v, digits);
            s += text;
        }
    }
    s += "\n  },\n  \"chord\": {";
    for (size_t l = 0; l < 2; ++l)
    {
        s += l == 0 ? "\"a\": [" : "], \"b\": [";
        const auto& c = patch.sound.chords[l];
        for (int i = 0; i < c.size; ++i)
            s += (i == 0 ? "" : ", ") + std::to_string(c.offsets[static_cast<size_t>(i)]);
    }
    return s + "]}\n}\n";
}

PresetResult readPreset(std::string_view text, Patch& patch)
{
    using Type = JsonValue::Type;
    const auto root = parseJson(text);
    if (!root || root->textOf("format") != "polysub-patch")
        return PresetResult::NotAPreset;
    const auto* version = root->find("version");
    if (version == nullptr || !version->is(Type::Number))
        return PresetResult::NotAPreset;
    if (version->number > formatVersion)
        return PresetResult::Newer;

    Patch p;
    if (const auto* meta = root->find("meta"))
    {
        if (auto name = cleanText(meta->textOf("name"), maxNameLength); !name.empty())
            p.name = std::move(name);
        const auto& categories = categoryLabels();
        if (const auto c = meta->textOf("category"); std::find(categories.begin(), categories.end(), c) != categories.end())
            p.category = c;
        p.author = cleanText(meta->textOf("author"), maxAuthorLength);
        p.comment = cleanText(meta->textOf("comment"), maxCommentLength);
    }
    if (const auto* params = root->find("params"))
    {
        std::vector<int> numbers; // continuous parameters found in the file
        for (size_t n = 0; n < params->keys.size(); ++n)
        {
            const auto& value = params->items[n];
            const int i = findParam(params->keys[n]);
            if (i < 0)
                continue;
            const auto& info = paramInfo(i);
            auto& x = p.sound.positions[static_cast<size_t>(i)];
            if (info.law == Law::Choice)
            {
                if (value.is(Type::String))
                    if (const auto at = std::find(info.labels->begin(), info.labels->end(), value.text);
                        at != info.labels->end())
                        x = info.positionOfIndex(static_cast<int>(at - info.labels->begin()));
            }
            else if (info.law == Law::Switch)
            {
                if (value.is(Type::Bool))
                    x = value.boolean ? 1 : 0;
            }
            else if (value.is(Type::Number))
            {
                x = info.positionOf(std::clamp(value.number, -1.0e6, 1.0e6));
                numbers.push_back(i);
            }
        }
        // Files of version 1 hold positions of ranges that have changed since. The other numbers are values.
        if (version->number < 2)
            for (const int i : numbers)
                if (const int law = lawParam(i); law >= 0)
                {
                    auto& x = p.sound.positions[static_cast<size_t>(i)];
                    x = positionFromVersion1(i, x, p.choice(law));
                }
    }
    if (const auto* chords = root->find("chord"))
        for (size_t l = 0; l < 2; ++l)
            if (const auto* c = chords->find(l == 0 ? "a" : "b"))
            {
                std::vector<int> offsets;
                for (const auto& item : c->is(Type::Array) ? c->items : std::vector<JsonValue>())
                    if (item.is(Type::Number))
                        offsets.push_back(static_cast<int>(std::clamp(item.number, -1.0, 100.0)));
                p.sound.chords[l] = makeChord(offsets);
            }
    patch = std::move(p);
    return PresetResult::Loaded;
}

std::string presetFileName(std::string_view name)
{
    std::string s(name);
    for (auto& c : s)
        if (std::string_view("\\/:*?\"<>|").find(c) != std::string_view::npos)
            c = '_';
    s.erase(s.find_last_not_of(". ") + 1);

    std::string stem = s.substr(0, s.find('.'));
    for (auto& c : stem)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    const bool isPort = stem.size() == 4 && (stem.starts_with("COM") || stem.starts_with("LPT")) && stem[3] >= '1' && stem[3] <= '9';
    if (s.empty() || isPort || stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL")
        s = "_" + s;
    return s + ".polysub";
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

        b.push_back(stressTest());
        return b;
    }();
    return bank;
}

} // namespace polysub
