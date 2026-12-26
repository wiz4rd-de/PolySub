// The size of the window under the zoom of the desktop, a scale reported by the host and the interface scale (§5).

#include "DesktopScale.h"
#include "Screen.h"

#if JUCE_WINDOWS
#define NOMINMAX
#include <windows.h>
#endif

using namespace polysub;
using namespace polysub::test;

namespace
{
struct DesktopZoom
{
    explicit DesktopZoom(double zoom) { desktop::useZoomForTests(zoom); }
    ~DesktopZoom() { desktop::useZoomForTests({}); }
    DesktopZoom(const DesktopZoom&) = delete;
    DesktopZoom& operator=(const DesktopZoom&) = delete;
};

/** The size of the editor with what JUCE adds for the window. */
juce::Point<int> shownSize(PolySubEditor& editor)
{
    const double platform = editor.getPeer()->getPlatformScaleFactor();
    return { juce::roundToInt(editor.getWidth() * platform), juce::roundToInt(editor.getHeight() * platform) };
}
} // namespace

TEST_CASE("The zoom in the X resources of the desktop")
{
    CHECK(desktop::zoomOfResources("*customization:\t-color\nXft.antialias:\t1\nXft.dpi:\t144\nXcursor.size:\t24\n") == 1.5);
    CHECK(desktop::zoomOfResources("Xft.dpi: 120") == 1.25);
    CHECK(desktop::zoomOfResources("Xft.dpi:96\n") == 1.0);
    CHECK(!desktop::zoomOfResources(""));
    CHECK(!desktop::zoomOfResources("Xft.dpiX:\t144\nother.Xft.dpi:\t144\n"));
    CHECK(!desktop::zoomOfResources("Xft.dpi:\tlarge\n"));
    CHECK(!desktop::zoomOfResources("Xft.dpi:\t0\n"));
}

TEST_CASE("The window follows the zoom of the desktop")
{
    Folders folders;
    Instance i;
    const DesktopZoom zoom(1.5);
    Screen s(i);
    CHECK(shownSize(*s) == juce::Point<int>(1920, 1200));
    CHECK(s->content().getBounds().getWidth() == PolySubEditor::width);
    s.click("Matrix"); // the pointer meets what is drawn
    CHECK(s.session().view() == View::Matrix);

    // The interface scale is relative to the desktop.
    s.session().changeSettings([](Settings& x) { x.scale = 75; });
    s.settle();
    CHECK(shownSize(*s) == juce::Point<int>(1440, 900));
    s.session().changeSettings([](Settings& x) { x.scale = 100; });

    // A change while the editor is open.
    desktop::useZoomForTests(1.25);
    s.settle();
    CHECK(shownSize(*s) == juce::Point<int>(1600, 1000));
}

TEST_CASE("A scale reported by the host decides, 1 does not")
{
    Folders folders;
    Instance i;
    const DesktopZoom zoom(1.5);
    Screen s(i);
    auto* peer = s->getPeer();
    peer->setCustomPlatformScaleFactor(1.0);
    s.settle();
    CHECK(shownSize(*s) == juce::Point<int>(1920, 1200));
    peer->setCustomPlatformScaleFactor(1.25);
    if (!peer->getCustomPlatformScaleFactor())
        return; // macOS scales every window itself
    s.settle();
    CHECK(shownSize(*s) == juce::Point<int>(1600, 1000));
}

#if JUCE_WINDOWS
TEST_CASE("The window has the pixels for the zoom of Windows")
{
    Folders folders;
    Instance i;
    Screen s(i);
    auto* peer = s->getPeer();
    peer->setCustomPlatformScaleFactor(1.5); // what JUCE sets for a monitor or a host with 150 %
    peer->updateBounds();
    s.settle();
    CHECK(s->getWidth() == PolySubEditor::width);
    RECT area {};
    REQUIRE(GetClientRect(static_cast<HWND>(peer->getNativeHandle()), &area));
    CHECK(area.right == 1920);
    CHECK(area.bottom == 1200);
}
#endif
