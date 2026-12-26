#pragma once

// Settings of the installation or the instance (§4.6), their file, and the folders on disk (§4.5).

#include "Engine.h"

#include <juce_core/juce_core.h>

#include <array>
#include <optional>
#include <string>

struct Settings
{
    double masterTune = 0; ///< cents
    int oversampling = 2;
    int scale = 100; ///< %
    bool animations = true;
    int velocityCurve = 1; ///< Soft, Linear, Hard
    bool softTakeover = false;
    bool programChange = true;
    std::array<std::int16_t, 128> ccMap = polysub::EngineSettings::defaultCcMap();
    std::string theme = "Standard";

    bool operator==(const Settings&) const = default;

    polysub::EngineSettings forEngine() const;
    /** The controller assigned to a parameter, or -1 (the lowest if there are several). */
    int controllerOf(int parameter) const;

    std::string toJson() const;
    /** Unknown members are ignored, missing or wrong ones keep their default. Nothing when the text is
        no settings file at all. */
    static std::optional<Settings> fromJson(std::string_view text);

    static constexpr std::array<int, 5> scales { 75, 100, 125, 150, 200 };
};

namespace places
{
/** ~/Library/Audio/Presets/Marco Funk/PolySub, %APPDATA%/Marco Funk/PolySub/Presets or
    ~/.config/Marco Funk/PolySub/Presets */
juce::File presetFolder();
juce::File settingsFile();
/** Tests use a folder of their own. An empty file goes back to the real places. */
void useRootForTests(const juce::File& root);

/** Writes a whole file through a temporary file and a rename; creates the folder. */
bool writeWholeFile(const juce::File& target, const std::string& text);
} // namespace places
