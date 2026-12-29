#include "Patch.h"

#include "Json.h"
#include "Upgrade.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cmath>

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

void placeInLayer(EnginePatch& sound, const EnginePatch& preset, int layer)
{
    const auto valueOf = [](const EnginePatch& p, int i) { return paramInfo(i).valueAt(p.positions[static_cast<size_t>(i)]); };
    const auto setValue = [&sound](int i, double v) { sound.positions[static_cast<size_t>(i)] = paramInfo(i).positionOf(v); };
    const int volume = patchParam(pp::volume), ownLevel = layerParam(layer, lp::layerLevel), otherLevel = layerParam(1 - layer, lp::layerLevel);

    for (int i = 0; i < lp::count; ++i)
        sound.positions[static_cast<size_t>(layerParam(layer, i))] = preset.positions[static_cast<size_t>(layerParam(0, i))];
    sound.chords[static_cast<size_t>(layer)] = preset.chords[0];

    const double decibels = valueOf(sound, volume);
    const double level = valueOf(sound, ownLevel) * std::pow(10.0, (valueOf(preset, volume) - decibels) / 20.0);
    setValue(ownLevel, std::min(level, 1.0));
    if (level > 1.0)
    {
        setValue(volume, decibels + 20.0 * std::log10(level));
        setValue(otherLevel, valueOf(sound, otherLevel) / level);
    }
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

namespace
{
class SoundPositions final : public PositionSource
{
public:
    explicit SoundPositions(const EnginePatch& patch) : sound(patch) {}
    double position(int index) const override { return sound.positions[static_cast<size_t>(index)]; }

private:
    const EnginePatch& sound;
};
} // namespace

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
        if (version->number < 3)
        {
            upgradePulseWidths(SoundPositions(p.sound), [&p](int i, double x) { p.sound.positions[static_cast<size_t>(i)] = x; });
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

} // namespace polysub
