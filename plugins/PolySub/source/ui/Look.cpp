#include "Look.h"

namespace
{
constexpr auto centred = juce::Justification::centred;
constexpr float startAngle = juce::MathConstants<float>::pi * 1.25f;
constexpr float sweep = juce::MathConstants<float>::pi * 1.5f;

float angleOf(double position) { return startAngle + sweep * static_cast<float>(position); }

void arc(juce::Graphics& g, juce::Point<float> c, float radius, double from, double to, float width)
{
    juce::Path p;
    p.addCentredArc(c.x, c.y, radius, radius, 0, angleOf(from), angleOf(to), true);
    g.strokePath(p, juce::PathStrokeType(width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
} // namespace

juce::Colour StandardLook::background(const ControlState& s, juce::Colour normal, juce::Colour hover) const
{
    const auto base = s.isHovered || s.isPressed ? hover : normal;
    return s.learning > 0 ? base.interpolatedWith(theme.accentHover, s.learning) : base;
}

void StandardLook::text(juce::Graphics& g, Area area, const juce::String& t, Weight weight, float size, juce::Colour colour,
                        juce::Justification justification) const
{
    g.setColour(colour);
    g.setFont(theme.font(weight, size));
    g.drawText(t, area, justification, true);
}

void StandardLook::knob(juce::Graphics& g, Area area, KnobShape shape, float diameter, const KnobState& s) const
{
    const auto whole = area;
    if (s.learning > 0)
    {
        g.setColour(theme.accentHover.withMultipliedAlpha(s.learning));
        g.fillRoundedRectangle(area, theme.controlRadius);
    }
    Area circle;
    if (shape == KnobShape::Beside)
    {
        circle = area.removeFromLeft(diameter).withSizeKeepingCentre(diameter, diameter);
        area.removeFromLeft(theme.dotSize);
        const auto rows = area.withSizeKeepingCentre(area.getWidth(), 2.4f * theme.labelSize);
        text(g, rows.withTrimmedBottom(rows.getHeight() / 2), s.label, Weight::Regular, theme.labelSize, theme.textSecondary, juce::Justification::centredLeft);
        text(g, rows.withTrimmedTop(rows.getHeight() / 2), s.value, Weight::Regular, theme.labelSize, theme.text, juce::Justification::centredLeft);
    }
    else
    {
        const bool isLarge = shape == KnobShape::Large;
        const float labelSize = isLarge ? theme.macroLabelSize : theme.labelSize;
        text(g, area.removeFromTop(1.25f * labelSize), s.label, isLarge ? Weight::Medium : Weight::Regular, labelSize, theme.text, centred);
        text(g, area.removeFromBottom(1.2f * labelSize), s.value, Weight::Regular, labelSize, theme.textSecondary, centred);
        circle = area.withSizeKeepingCentre(diameter, diameter);
    }

    const auto c = circle.getCentre();
    const float r = 0.5f * circle.getWidth() - 0.5f * theme.knobLine;
    g.setColour(theme.raised);
    g.fillEllipse(juce::Rectangle<float>(2 * r, 2 * r).withCentre(c).reduced(1.8f * theme.knobLine));
    g.setColour(s.isHovered || s.isPressed ? theme.lineStrong : theme.knobTrack);
    arc(g, c, r, 0, 1, theme.knobLine);
    g.setColour(theme.accentHighlight);
    if (s.isBipolar)
        arc(g, c, r, juce::jmin(0.5, s.position), juce::jmax(0.5, s.position), theme.knobLine);
    else
        arc(g, c, r, 0, s.position, theme.knobLine);
    g.setColour(theme.text);
    juce::Path pointer;
    pointer.startNewSubPath(c.getPointOnCircumference(0.3f * r, angleOf(s.position)));
    pointer.lineTo(c.getPointOnCircumference(0.7f * r, angleOf(s.position)));
    g.strokePath(pointer, juce::PathStrokeType(theme.pointerLine, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (s.hasRing)
    {
        const float outer = r + 1.5f * theme.ringLine;
        g.setColour(s.ringColour.withMultipliedAlpha(theme.guide));
        arc(g, c, outer, 0, 1, theme.ringLine);
        g.setColour(s.ringColour);
        const double amount = 0.5 + 0.5 * s.ringAmount;
        arc(g, c, outer, juce::jmin(0.5, amount), juce::jmax(0.5, amount), theme.ringLine);
    }
    const auto count = static_cast<float>(s.dots.size());
    float x = c.x - 0.5f * (count - 1) * 1.4f * theme.dotSize;
    for (const auto dot : s.dots)
    {
        sourceDot(g, { x, circle.getBottom() - 0.5f * theme.dotSize }, theme.dotSize, dot);
        x += 1.4f * theme.dotSize;
    }
    if (s.moreDots > 0)
        text(g, Area(x, circle.getBottom() - theme.labelSize, 4 * theme.dotSize, theme.labelSize), "+" + juce::String(s.moreDots), Weight::SemiBold, theme.labelSize, theme.text, juce::Justification::centredLeft);
    if (s.hasFocusRing)
        focusRing(g, whole);
}

void StandardLook::toggle(juce::Graphics& g, Area area, const juce::String& t, const ControlState& s) const
{
    g.setColour(s.isOn ? background(s, theme.accentHighlight, theme.accentHighlight.brighter()) : background(s, theme.raised, theme.raisedHover));
    g.fillRoundedRectangle(area, theme.controlRadius);
    text(g, area.reduced(theme.smallRadius, 0), t, s.isOn ? Weight::SemiBold : Weight::Regular, theme.buttonSize, s.isOn ? theme.onHighlight : theme.text, centred);
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::switchTrough(juce::Graphics& g, Area area, const ControlState& s) const
{
    g.setColour(background(s, theme.inset, theme.inset));
    g.fillRoundedRectangle(area, theme.controlRadius);
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::switchPart(juce::Graphics& g, Area area, const juce::String& t, const ControlState& s) const
{
    if (s.isOn || s.isHovered)
    {
        g.setColour(s.isOn ? theme.text : theme.raised);
        g.fillRoundedRectangle(area, theme.keyRadius);
    }
    text(g, area, t, s.isOn ? Weight::SemiBold : Weight::Regular, theme.buttonSize, s.isOn ? theme.window : theme.text, centred);
}

void StandardLook::selector(juce::Graphics& g, Area area, const juce::String& t, const ControlState& s) const
{
    g.setColour(background(s, theme.inset, theme.inset));
    g.fillRoundedRectangle(area, theme.controlRadius);
    g.setColour(s.isHovered ? theme.lineStrong : theme.line);
    g.drawRoundedRectangle(area.reduced(0.5f * theme.hairline), theme.controlRadius, theme.hairline);
    auto inner = area.reduced(theme.controlRadius + theme.hairline, 0);
    const auto arrow = inner.removeFromRight(1.4f * theme.dotSize).withSizeKeepingCentre(1.4f * theme.dotSize, 0.8f * theme.dotSize);
    juce::Path p;
    p.startNewSubPath(arrow.getTopLeft());
    p.lineTo(arrow.getCentreX(), arrow.getBottom());
    p.lineTo(arrow.getTopRight());
    g.setColour(theme.textSecondary);
    g.strokePath(p, juce::PathStrokeType(theme.thinLine));
    text(g, inner, t, Weight::Regular, theme.buttonSize, theme.text, juce::Justification::centredLeft);
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::characterButton(juce::Graphics& g, Area area, const juce::String& label, const ControlState& s) const
{
    g.setColour(background(s, theme.accent, theme.accentHover));
    g.fillRoundedRectangle(area, theme.controlRadius);
    auto inner = area.reduced(1.6f * theme.controlRadius, 0);
    const auto arrow = inner.removeFromRight(1.6f * theme.dotSize).withSizeKeepingCentre(1.6f * theme.dotSize, theme.dotSize);
    juce::Path p;
    p.addTriangle(arrow.getTopLeft(), arrow.getTopRight(), { arrow.getCentreX(), arrow.getBottom() });
    g.setColour(theme.text);
    g.fillPath(p);
    text(g, inner, label, Weight::SemiBold, theme.characterSize, theme.text, juce::Justification::centredLeft);
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::plainButton(juce::Graphics& g, Area area, const juce::String& t, const ControlState& s) const
{
    toggle(g, area, t, s);
}

void StandardLook::synthButton(juce::Graphics& g, Area area, const juce::String& t, const ControlState& s) const
{
    g.setColour(s.isOn ? theme.accent : background(s, theme.chip, theme.raisedHover));
    g.fillRoundedRectangle(area, theme.controlRadius);
    text(g, area, t, Weight::SemiBold, theme.characterSize, theme.text, centred);
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::iconButton(juce::Graphics& g, Area area, const juce::Path& icon, bool hasBackground, const ControlState& s) const
{
    if (hasBackground || s.isHovered || s.learning > 0)
    {
        g.setColour(s.isOn ? theme.accentHighlight : background(s, theme.raised, theme.raisedHover));
        g.fillRoundedRectangle(area, theme.controlRadius);
    }
    g.setColour(s.isOn ? theme.onHighlight : theme.text);
    const auto box = icon.getBounds();
    g.strokePath(icon, juce::PathStrokeType(theme.iconLine, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded),
                 juce::AffineTransform::translation(area.getCentre() - box.getCentre()));
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::chip(juce::Graphics& g, Area area, const juce::String& t, const juce::String& count, juce::Colour dot, const ControlState& s) const
{
    g.setColour(s.isOn ? dot : background(s, theme.chip, theme.raisedHover));
    g.fillRoundedRectangle(area, theme.controlRadius);
    const auto colour = s.isOn ? theme.window : theme.text;
    const auto font = theme.font(Weight::SemiBold, theme.valueSize);
    const auto all = count.isEmpty() ? t : t + "  " + count;
    const float width = juce::GlyphArrangement::getStringWidth(font, all) + 3 * theme.dotSize + 2;
    auto inner = area.withSizeKeepingCentre(juce::jmin(width, area.getWidth() - theme.dotSize), area.getHeight());
    const auto left = inner.removeFromLeft(3 * theme.dotSize);
    sourceDot(g, { left.getX() + theme.dotSize, left.getCentreY() }, 1.8f * theme.dotSize, s.isOn ? theme.window : dot);
    text(g, inner, all, s.isOn ? Weight::SemiBold : Weight::Regular, theme.valueSize, colour, juce::Justification::centredLeft);
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::slider(juce::Graphics& g, Area area, double position, const ControlState& s) const
{
    const float r = theme.handleRadius;
    const auto line = area.reduced(r, 0);
    const float y = line.getCentreY();
    const float x = line.getX() + line.getWidth() * static_cast<float>(position);
    if (s.learning > 0)
    {
        g.setColour(theme.accentHover.withMultipliedAlpha(s.learning));
        g.fillRoundedRectangle(area, theme.controlRadius);
    }
    g.setColour(s.isHovered ? theme.lineStrong : theme.knobTrack);
    g.drawLine(line.getX(), y, line.getRight(), y, theme.knobLine);
    g.setColour(theme.accentHighlight);
    g.drawLine(line.getCentreX(), y, x, y, theme.knobLine);
    g.setColour(theme.text);
    g.fillEllipse(Area(2 * r, 2 * r).withCentre({ x, y }));
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::handle(juce::Graphics& g, juce::Point<float> centre, juce::Colour colour, bool isFilled, bool isDragged) const
{
    const float r = isDragged ? theme.handleRadiusDragged : theme.handleRadius;
    const auto circle = Area(2 * r, 2 * r).withCentre(centre).reduced(0.5f * theme.iconLine);
    g.setColour(isFilled ? colour : theme.inset);
    g.fillEllipse(circle);
    g.setColour(isFilled ? theme.handle : colour);
    g.drawEllipse(circle, theme.iconLine);
}

void StandardLook::card(juce::Graphics& g, Area area, const ControlState& s) const
{
    g.setColour(s.isOn ? theme.accent : background(s, theme.chip, theme.raisedHover));
    g.fillRoundedRectangle(area, theme.panelRadius);
    if (s.hasFocusRing)
        focusRing(g, area);
}

void StandardLook::panel(juce::Graphics& g, Area area) const
{
    g.setColour(theme.panel);
    g.fillRoundedRectangle(area, theme.panelRadius);
}

void StandardLook::inset(juce::Graphics& g, Area area) const
{
    g.setColour(theme.inset);
    g.fillRoundedRectangle(area, theme.controlRadius);
}

void StandardLook::block(juce::Graphics& g, Area area) const
{
    g.setColour(theme.line);
    g.drawRoundedRectangle(area.reduced(0.5f * theme.hairline), theme.controlRadius, theme.hairline);
}

void StandardLook::dialog(juce::Graphics& g, Area area) const
{
    g.setColour(theme.panel);
    g.fillRoundedRectangle(area, theme.dialogRadius);
    g.setColour(theme.line);
    g.drawRoundedRectangle(area.reduced(0.5f * theme.hairline), theme.dialogRadius, theme.hairline);
}

void StandardLook::focusRing(juce::Graphics& g, Area area) const
{
    g.setColour(theme.focus);
    g.drawRoundedRectangle(area.reduced(theme.hairline), theme.controlRadius, 2 * theme.hairline);
}

void StandardLook::sourceDot(juce::Graphics& g, juce::Point<float> centre, float size, juce::Colour colour) const
{
    g.setColour(colour);
    g.fillEllipse(Area(size, size).withCentre(centre));
}
