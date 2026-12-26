#pragma once

// The one table of colours, sizes and line widths (R-U6). Nothing else in the interface contains such
// values; scripts/check-theme-literals.sh makes sure of it.

#include "Params.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

enum class Weight
{
    Regular,
    Medium,
    SemiBold
};

struct Theme
{
    // ---- Surfaces and text ----
    juce::Colour window, frame, panel, inset, raised, raisedHover, chip, line, lineStrong;
    juce::Colour text, textSecondary, accent, accentHover, accentHighlight, accentDark, onHighlight, warning;
    juce::Colour knobTrack, focus, handle, veil, shadow, transparent;
    juce::Colour whiteKey, blackKey, meterTrack;
    std::array<juce::Colour, polysub::numSources> source; ///< by modulation source

    // ---- Type, in px at 100 % ----
    float labelSize, valueSize, headingSize, noteSize, buttonSize, characterSize, tipSize;
    float dialogTitleSize, viewTitleSize, patchNameSize, wordMarkSize, macroLabelSize;

    // ---- Shapes ----
    float panelRadius, dialogRadius, controlRadius, smallRadius, keyRadius;
    float hairline, thinLine, graphLine, knobLine, pointerLine, iconLine, ringLine;
    float handleRadius, handleRadiusDragged, dotSize;
    float dash[2];

    // ---- Opacity ----
    float dimmed, inactiveButton, inactiveColumn, unusedRow, graphFill, guide;

    juce::Font font(Weight weight, float size) const;
    /** The table of the theme "Standard". */
    static const Theme& standard();
};
