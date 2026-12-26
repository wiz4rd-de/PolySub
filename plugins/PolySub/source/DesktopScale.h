#pragma once

// The zoom of the desktop. macOS and Windows announce it in ways that JUCE follows. On Linux, JUCE knows only
// the whole factors of GNOME; KDE Plasma and others announce 125 % or 150 % as the resource Xft.dpi, where
// 96 dpi stand for 100 %.

#include <juce_gui_basics/juce_gui_basics.h>

#include <optional>

namespace desktop
{
/** The zoom in the X resources of a screen: 1.5 for a line "Xft.dpi: 144". */
std::optional<double> zoomOfResources(const juce::String& resources);

/** The factor by which the content of a window has to be enlarged in addition to what JUCE and the host do, 1 on
    macOS and Windows. A host that reports a scale other than 1 decides alone. Without a window, the factor is
    that of a window on the main display. */
double missingZoom(const juce::ComponentPeer* window);

/** Tests set the zoom that the desktop announces; nothing goes back to the real one. */
void useZoomForTests(std::optional<double> zoom);
} // namespace desktop
