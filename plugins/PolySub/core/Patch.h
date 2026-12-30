#pragma once

// A complete sound with its texts (§4.4), the actions that set many parameters at once, and the factory
// bank of Appendix A.

#include "Engine.h"
#include "Format.h"

#include <string>
#include <vector>

namespace polysub
{

struct Patch
{
    EnginePatch sound = EnginePatch::init();
    std::string name = "Init", category = "Other", author, comment;

    void set(const std::string& id, double value);       ///< value in the unit of §4.2
    void setPosition(const std::string& id, double x);
    int choice(int index) const { return paramInfo(index).indexAt(sound.positions[static_cast<size_t>(index)]); }
};

const std::vector<std::string>& categoryLabels(); ///< the twelve of §4.4
inline constexpr int maxNameLength = 32, maxAuthorLength = 32, maxCommentLength = 200; ///< characters

/** Removes control characters and outer spaces and cuts to `maxLength` Unicode characters. */
std::string cleanText(std::string_view text, int maxLength);
/** The chord of these offsets (§4.4): sorted, without doubles, from 0 to 24, at most eight. */
Chord makeChord(std::vector<int> offsets);

// ---- Preset files (§4.5) ----
enum class PresetResult
{
    Loaded,
    NotAPreset,
    Newer
};
std::string writePreset(const Patch& patch);
/** Leaves `patch` alone unless the result is Loaded. */
PresetResult readPreset(std::string_view text, Patch& patch);
/** The file name of a preset of this name, with the extension. */
std::string presetFileName(std::string_view name);

/** Parameters of a layer that carry a style, in the order of §5.2: oscillators, filter, envelopes, LFOs. */
const std::vector<int>& styleParams();
/** One style for every stage of a layer, and the effect chain of that synth (R-E18, F-5). Calls
    `change(global parameter index, position)` for each of the 14 + 5 parameters. */
template <typename Change>
void forAllStyles(int layer, int style, Change&& change)
{
    for (const int local : styleParams())
        change(layerParam(layer, local), paramInfo(local).positionOfIndex(style));
    const auto e = styleEffects(style);
    change(layerParam(layer, lp::ringOn), e.ring ? 1.0 : 0.0);
    change(layerParam(layer, lp::resOn), e.resonators ? 1.0 : 0.0);
    change(layerParam(layer, lp::fx(0, lp::FxType)), paramInfo(lp::fx(0, lp::FxType)).positionOfIndex(e.fx1));
    change(layerParam(layer, lp::fx(1, lp::FxType)), paramInfo(lp::fx(1, lp::FxType)).positionOfIndex(e.fx2));
    change(layerParam(layer, lp::dlyOn), e.delay ? 1.0 : 0.0);
}

/** Puts layer A of `preset` into one layer of `sound`; the other layer and the settings of the patch stay. The patch
    volumes of the presets bring them to the same loudness (Appendix A.13), so the difference goes into the layer levels.
    Only where the new layer would have to be louder than its level allows, the patch volume rises and the level of the
    other layer falls by as much. */
void placeInLayer(EnginePatch& sound, const EnginePatch& preset, int layer);

/** The style shared by all stages of a layer, or -1. */
int commonStyle(const PositionSource& all, int layer);
/** "all J6" or the distinct labels in order of appearance (§5.2). */
std::string characterSummary(const EnginePatch& patch);

/** The 65 factory presets: Init, the nine recipes in the order of the styles, six hybrids, twelve further sounds, four sounds
    per style, Grand tour. */
const std::vector<Patch>& factoryBank();
/** The recipe of one style (Appendix A.1 to A.9). */
inline const Patch& recipe(int style) { return factoryBank()[static_cast<size_t>(1 + style)]; }

} // namespace polysub
