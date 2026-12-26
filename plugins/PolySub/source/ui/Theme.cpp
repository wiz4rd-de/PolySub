#include "Theme.h"

#include "BinaryData.h"

using namespace polysub;

namespace
{
struct Typefaces
{
    juce::Typeface::Ptr regular = load(BinaryData::BarlowSemiCondensedRegular_ttf, BinaryData::BarlowSemiCondensedRegular_ttfSize);
    juce::Typeface::Ptr medium = load(BinaryData::BarlowSemiCondensedMedium_ttf, BinaryData::BarlowSemiCondensedMedium_ttfSize);
    juce::Typeface::Ptr semiBold = load(BinaryData::BarlowSemiCondensedSemiBold_ttf, BinaryData::BarlowSemiCondensedSemiBold_ttfSize);

    static juce::Typeface::Ptr load(const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(size));
    }
};
} // namespace

juce::Font Theme::font(Weight weight, float size) const
{
    static const juce::SharedResourcePointer<Typefaces> faces;
    const auto& face = weight == Weight::Regular ? faces->regular : (weight == Weight::Medium ? faces->medium : faces->semiBold);
    return juce::Font(juce::FontOptions(face).withPointHeight(size));
}

const Theme& Theme::standard()
{
    static const Theme theme = []
    {
        const auto rgb = [](juce::uint32 c) { return juce::Colour(0xff000000u | c); };
        Theme t;
        t.window = rgb(0x16191a);
        t.frame = rgb(0x0f1112);
        t.panel = rgb(0x232728);
        t.inset = rgb(0x191c1d);
        t.raised = rgb(0x33383a);
        t.raisedHover = rgb(0x3d4346);
        t.chip = rgb(0x2d3234);
        t.line = rgb(0x45494b);
        t.lineStrong = rgb(0x6a7173);
        t.text = rgb(0xf1efe9);
        t.textSecondary = rgb(0xb9bcb8);
        t.accent = rgb(0x17666f);
        t.accentHover = rgb(0x1e7a85);
        t.accentHighlight = rgb(0x8fd6dd);
        t.accentDark = rgb(0x3d7f87);
        t.onHighlight = rgb(0x12282b);
        t.warning = rgb(0xff9350);
        t.knobTrack = rgb(0x45494b);
        t.focus = rgb(0xffffff);
        t.handle = rgb(0xf1efe9);
        t.veil = juce::Colour(0xc80a0c0d);
        t.shadow = juce::Colour(0x80000000);
        t.transparent = juce::Colour(0x00000000);
        t.whiteKey = rgb(0xe4e2dc);
        t.blackKey = rgb(0x24282a);
        t.meterTrack = rgb(0x2d3234);

        t.source.fill(rgb(0x8fd6dd)); // Key, Lag, Tracks, Ramps, Vibrato
        t.source[SrcNone] = rgb(0x45494b);
        t.source[SrcEnv1] = rgb(0xff9350);
        t.source[SrcEnv2] = rgb(0x62c9ff);
        t.source[SrcEnv3] = t.source[SrcEnv4] = t.source[SrcEnv5] = rgb(0xffb98a);
        t.source[SrcLfo1] = rgb(0xcbe14e);
        t.source[SrcLfo2] = rgb(0xff8dc0);
        t.source[SrcLfo3] = t.source[SrcLfo4] = t.source[SrcLfo5] = rgb(0xe3ee9a);
        t.source[SrcVelocity] = t.source[SrcReleaseVelocity] = rgb(0xbca8ff);
        t.source[SrcPressure] = rgb(0xffd75e);
        t.source[SrcWheel] = t.source[SrcBend] = t.source[SrcPedal1] = t.source[SrcPedal2] = rgb(0x6be3b9);

        t.labelSize = 12;
        t.valueSize = 13;
        t.headingSize = 15;
        t.noteSize = 12;
        t.buttonSize = 13;
        t.characterSize = 15;
        t.tipSize = 13;
        t.dialogTitleSize = 22;
        t.viewTitleSize = 19;
        t.patchNameSize = 32;
        t.wordMarkSize = 24;
        t.macroLabelSize = 14;

        t.panelRadius = 8;
        t.dialogRadius = 12;
        t.controlRadius = 5;
        t.smallRadius = 3;
        t.keyRadius = 4;
        t.hairline = 1;
        t.thinLine = 1.5f;
        t.graphLine = 2.5f;
        t.knobLine = 3;
        t.pointerLine = 2.4f;
        t.iconLine = 1.8f;
        t.ringLine = 3;
        t.handleRadius = 6;
        t.handleRadiusDragged = 8;
        t.dotSize = 5;
        t.dash[0] = t.dash[1] = 4;

        t.dimmed = 0.42f;
        t.inactiveButton = 0.4f;
        t.inactiveColumn = 0.75f;
        t.unusedRow = 0.6f;
        t.graphFill = 0.14f;
        t.guide = 0.35f;
        return t;
    }();
    return theme;
}
