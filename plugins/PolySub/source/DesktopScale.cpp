#if defined(__linux__)
#define JUCE_GUI_BASICS_INCLUDE_XHEADERS 1
#endif

#include "DesktopScale.h"

namespace
{
constexpr double dpiWithoutZoom = 96;

std::optional<double>& testZoom()
{
    static std::optional<double> zoom;
    return zoom;
}

std::optional<double> zoomOfDpi(double dpi)
{
    if (dpi < 48 || dpi > 768) // no zoom of a desktop, or not a number
        return {};
    return dpi / dpiWithoutZoom;
}

#if JUCE_LINUX
std::optional<double> readZoom()
{
    auto* windows = juce::XWindowSystem::getInstance();
    auto* display = windows->getDisplay();
    if (display == nullptr)
        return {};
    {
        // Xlib keeps the resources of the moment it connected; the property has the current ones.
        const juce::XWindowSystemUtilities::ScopedXLock lock;
        const auto root = juce::X11Symbols::getInstance()->xRootWindow(display, 0);
        const juce::XWindowSystemUtilities::GetXProperty resources(display, root, XA_RESOURCE_MANAGER, 0, 1 << 18, false, XA_STRING);
        if (resources.success && resources.data != nullptr && resources.actualFormat == 8)
            if (const auto zoom = desktop::zoomOfResources(juce::String::fromUTF8(reinterpret_cast<const char*>(resources.data), static_cast<int>(resources.numItems))))
                return zoom;
    }
    if (auto* settings = windows->getXSettings())
        if (const auto dpi = settings->getSetting("Xft/DPI"); dpi.isValid())
            return zoomOfDpi(dpi.integerValue / 1024.0);
    return {};
}
#endif

/** Nothing where JUCE follows the desktop by itself. */
std::optional<double> announcedZoom()
{
    if (testZoom())
        return testZoom();
#if JUCE_LINUX
    // The editors ask many times per second.
    static std::optional<double> zoom;
    static double lastRead = -10000;
    if (const double now = juce::Time::getMillisecondCounterHiRes(); now - lastRead > 1000)
    {
        lastRead = now;
        zoom = readZoom();
    }
    return zoom;
#else
    return {};
#endif
}
} // namespace

namespace desktop
{

std::optional<double> zoomOfResources(const juce::String& resources)
{
    for (const auto& line : juce::StringArray::fromLines(resources))
        if (line.upToFirstOccurrenceOf(":", false, false).trim() == "Xft.dpi")
            return zoomOfDpi(line.fromFirstOccurrenceOf(":", false, false).trim().getDoubleValue());
    return {};
}

double missingZoom(const juce::ComponentPeer* window)
{
    const auto zoom = announcedZoom();
    if (!zoom)
        return 1;
    const auto& desktop = juce::Desktop::getInstance();
    double known = 1;
    if (window != nullptr)
    {
        // Many hosts report 1 whatever the desktop is set to.
        if (const auto host = window->getCustomPlatformScaleFactor(); host && !juce::approximatelyEqual(*host, 1.0))
            return 1;
        known = window->getPlatformScaleFactor() * desktop.getGlobalScaleFactor();
    }
    else if (const auto* display = desktop.getDisplays().getPrimaryDisplay())
        known = display->scale;
    return known > 0 ? *zoom / known : 1;
}

void useZoomForTests(std::optional<double> zoom) { testZoom() = zoom; }

} // namespace desktop
