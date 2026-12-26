#pragma once

// How controls are drawn (R-U6). The classes in Controls.h handle the behaviour and hand the state to
// a Look; another look can replace this one without touching them.

#include "Theme.h"

#include <vector>

struct ControlState
{
    bool isOn = false;
    bool isHovered = false;
    bool isPressed = false;
    bool hasFocusRing = false;
    float learning = 0; ///< 0: no, otherwise the brightness of the pulse
};

struct KnobState : ControlState
{
    double position = 0;
    bool isBipolar = false;
    juce::String label, value;
    std::vector<juce::Colour> dots;
    int moreDots = 0;
    bool hasRing = false;    ///< assign mode
    double ringAmount = 0;   ///< -1..1
    juce::Colour ringColour;
};

enum class KnobShape
{
    Normal, ///< label above, value below
    Large,  ///< the macros
    Beside  ///< label and value to the right (header)
};

class Look
{
public:
    explicit Look(const Theme& t) : theme(t) {}
    virtual ~Look() = default;

    using Area = juce::Rectangle<float>;
    virtual void knob(juce::Graphics& g, Area area, KnobShape shape, float diameter, const KnobState& s) const = 0;
    virtual void toggle(juce::Graphics& g, Area area, const juce::String& text, const ControlState& s) const = 0;
    /** One part of a multi-way switch; the trough is drawn once behind all parts. */
    virtual void switchTrough(juce::Graphics& g, Area area, const ControlState& s) const = 0;
    virtual void switchPart(juce::Graphics& g, Area area, const juce::String& text, const ControlState& s) const = 0;
    virtual void selector(juce::Graphics& g, Area area, const juce::String& text, const ControlState& s) const = 0;
    virtual void characterButton(juce::Graphics& g, Area area, const juce::String& label, const ControlState& s) const = 0;
    virtual void plainButton(juce::Graphics& g, Area area, const juce::String& text, const ControlState& s) const = 0;
    /** The big buttons J8 to PS: lit in the accent colour. */
    virtual void synthButton(juce::Graphics& g, Area area, const juce::String& text, const ControlState& s) const = 0;
    virtual void iconButton(juce::Graphics& g, Area area, const juce::Path& icon, bool hasBackground, const ControlState& s) const = 0;
    virtual void chip(juce::Graphics& g, Area area, const juce::String& text, const juce::String& count, juce::Colour dot, const ControlState& s) const = 0;
    virtual void slider(juce::Graphics& g, Area area, double position, const ControlState& s) const = 0;
    virtual void handle(juce::Graphics& g, juce::Point<float> centre, juce::Colour colour, bool isFilled, bool isDragged) const = 0;
    virtual void card(juce::Graphics& g, Area area, const ControlState& s) const = 0;
    virtual void panel(juce::Graphics& g, Area area) const = 0;
    virtual void inset(juce::Graphics& g, Area area) const = 0;
    /** The outline around a block inside a panel. */
    virtual void block(juce::Graphics& g, Area area) const = 0;
    virtual void dialog(juce::Graphics& g, Area area) const = 0;
    virtual void focusRing(juce::Graphics& g, Area area) const = 0;
    virtual void sourceDot(juce::Graphics& g, juce::Point<float> centre, float size, juce::Colour colour) const = 0;

    const Theme& theme;
};

class StandardLook final : public Look
{
public:
    using Look::Look;
    void knob(juce::Graphics&, Area, KnobShape, float diameter, const KnobState&) const override;
    void toggle(juce::Graphics&, Area, const juce::String&, const ControlState&) const override;
    void switchTrough(juce::Graphics&, Area, const ControlState&) const override;
    void switchPart(juce::Graphics&, Area, const juce::String&, const ControlState&) const override;
    void selector(juce::Graphics&, Area, const juce::String&, const ControlState&) const override;
    void characterButton(juce::Graphics&, Area, const juce::String&, const ControlState&) const override;
    void plainButton(juce::Graphics&, Area, const juce::String&, const ControlState&) const override;
    void synthButton(juce::Graphics&, Area, const juce::String&, const ControlState&) const override;
    void iconButton(juce::Graphics&, Area, const juce::Path&, bool hasBackground, const ControlState&) const override;
    void chip(juce::Graphics&, Area, const juce::String&, const juce::String&, juce::Colour, const ControlState&) const override;
    void slider(juce::Graphics&, Area, double position, const ControlState&) const override;
    void handle(juce::Graphics&, juce::Point<float>, juce::Colour, bool isFilled, bool isDragged) const override;
    void card(juce::Graphics&, Area, const ControlState&) const override;
    void panel(juce::Graphics&, Area) const override;
    void inset(juce::Graphics&, Area) const override;
    void block(juce::Graphics&, Area) const override;
    void dialog(juce::Graphics&, Area) const override;
    void focusRing(juce::Graphics&, Area) const override;
    void sourceDot(juce::Graphics&, juce::Point<float>, float size, juce::Colour) const override;

private:
    juce::Colour background(const ControlState& s, juce::Colour normal, juce::Colour hover) const;
    void text(juce::Graphics&, Area, const juce::String&, Weight, float size, juce::Colour, juce::Justification) const;
};
