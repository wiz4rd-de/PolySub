#include "Settings.h"

#include "Json.h"

#include <algorithm>

using polysub::JsonValue;

namespace
{
const char* const velocityCurves[] = { "Soft", "Linear", "Hard" };

juce::File& testRoot()
{
    static juce::File root;
    return root;
}
} // namespace

polysub::EngineSettings Settings::forEngine() const
{
    polysub::EngineSettings s;
    s.masterTune = masterTune;
    s.oversampling = oversampling;
    s.velocityCurve = velocityCurve;
    s.softTakeover = softTakeover;
    s.ccMap = ccMap;
    return s;
}

int Settings::controllerOf(int parameter) const
{
    for (size_t n = 0; n < ccMap.size(); ++n)
        if (ccMap[n] == parameter)
            return static_cast<int>(n);
    return -1;
}

std::string Settings::toJson() const
{
    const auto flag = [](bool on) { return std::string(on ? "true" : "false"); };
    std::string s = "{\n  \"format\": \"polysub-settings\",\n  \"version\": 1,\n";
    s += "  \"masterTune\": " + polysub::jsonNumber(masterTune) + ",\n";
    s += "  \"oversampling\": " + std::to_string(oversampling) + ",\n";
    s += "  \"scale\": " + std::to_string(scale) + ",\n";
    s += "  \"animations\": " + flag(animations) + ",\n";
    s += "  \"velocityCurve\": \"" + std::string(velocityCurves[velocityCurve]) + "\",\n";
    s += "  \"softTakeover\": " + flag(softTakeover) + ",\n";
    s += "  \"programChange\": " + flag(programChange) + ",\n";
    s += "  \"theme\": " + polysub::jsonString(theme) + ",\n  \"ccMap\": [";
    bool first = true;
    for (size_t n = 0; n < ccMap.size(); ++n)
        if (ccMap[n] >= 0)
        {
            s += (first ? "" : ", ") + ("{\"controller\": " + std::to_string(n)) + ", \"parameter\": "
                 + polysub::jsonString(polysub::paramInfo(ccMap[n]).id) + "}";
            first = false;
        }
    return s + "]\n}\n";
}

std::optional<Settings> Settings::fromJson(std::string_view text)
{
    using Type = JsonValue::Type;
    const auto root = polysub::parseJson(text);
    if (!root || root->textOf("format") != "polysub-settings")
        return {};
    Settings s;
    const auto number = [&root](const char* name, double fallback)
    {
        const auto* v = root->find(name);
        return v != nullptr && v->is(Type::Number) ? v->number : fallback;
    };
    const auto flag = [&root](const char* name, bool fallback)
    {
        const auto* v = root->find(name);
        return v != nullptr && v->is(Type::Bool) ? v->boolean : fallback;
    };
    s.masterTune = std::clamp(number("masterTune", 0), -100.0, 100.0);
    s.oversampling = number("oversampling", 2) >= 4 ? 4 : 2;
    const auto scale = static_cast<int>(std::clamp(number("scale", 100), 0.0, 1000.0));
    if (std::find(scales.begin(), scales.end(), scale) != scales.end())
        s.scale = scale;
    s.animations = flag("animations", true);
    s.softTakeover = flag("softTakeover", false);
    s.programChange = flag("programChange", true);
    for (int i = 0; i < 3; ++i)
        if (root->textOf("velocityCurve") == velocityCurves[i])
            s.velocityCurve = i;
    if (const auto* map = root->find("ccMap"); map != nullptr && map->is(Type::Array))
    {
        s.ccMap.fill(-1);
        for (const auto& entry : map->items)
        {
            const auto* controller = entry.find("controller");
            const int parameter = polysub::findParam(entry.textOf("parameter"));
            if (controller == nullptr || !controller->is(Type::Number) || parameter < 0)
                continue;
            const auto n = static_cast<int>(std::clamp(controller->number, 0.0, 127.0));
            if (!polysub::isReservedController(n))
                s.ccMap[static_cast<size_t>(n)] = static_cast<std::int16_t>(parameter);
        }
    }
    return s;
}

namespace places
{

juce::File presetFolder()
{
    if (testRoot() != juce::File())
        return testRoot().getChildFile("PolySub").getChildFile("Presets");
    const auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    return base.getChildFile("Audio/Presets/Marco Funk/PolySub");
#else
    return base.getChildFile("Marco Funk").getChildFile("PolySub").getChildFile("Presets");
#endif
}

juce::File settingsFile() { return presetFolder().getParentDirectory().getChildFile("settings.json"); }

void useRootForTests(const juce::File& root) { testRoot() = root; }

bool writeWholeFile(const juce::File& target, const std::string& text)
{
    if (!target.getParentDirectory().isDirectory() && target.getParentDirectory().createDirectory().failed())
        return false;
    return target.replaceWithData(text.data(), text.size());
}

} // namespace places
