#pragma once

// The controls: one component per parameter (R-U1, R-U2). Their component IDs are the parameter IDs.

#include "Ui.h"

/** Base of everything that can be focused and has a status text. */
class Control : public juce::Component, public StatusSource, public juce::SettableTooltipClient
{
public:
    explicit Control(Ui& u);

    void setAccessibleName(const juce::String& name) { setTitle(name); }
    /** Draws the control dimmed; it stays operable (R-U3). */
    bool isDimmed() const { return dimmed; }

    void paint(juce::Graphics& g) final;
    void mouseEnter(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void focusGained(FocusChangeType cause) override;
    void focusLost(FocusChangeType) override;
    /** Reads the values again; called when something has changed. */
    virtual void refresh() {}

protected:
    virtual void draw(juce::Graphics& g) = 0;
    void setDimmed(bool isNowDimmed);
    ControlState state(bool isOn = false) const;
    const Look& look() const { return *ui.look; }
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat(); }

    Ui& ui;
    bool pressed = false, showsFocus = false;
    float learning = 0;

private:
    bool dimmed = false;
};

/** A push button with an action of its own. */
class ActionButton : public Control
{
public:
    enum class Kind
    {
        Plain,
        Synth,
        Icon,
        IconOnRaised,
        Character
    };
    ActionButton(Ui& u, const juce::String& text, std::function<void()> action, Kind kind = Kind::Plain);

    void setText(const juce::String& text);
    const juce::String& text() const { return label; }
    void setLit(bool isLit);
    bool isLit() const { return lit; }
    void setIcon(const juce::Path& newIcon) { icon = newIcon; }
    void setFaded(bool isFaded) { setAlpha(isFaded ? ui.theme.inactiveButton : 1.0f); }
    std::function<void()> onClick;
    std::function<void()> onContextMenu;
    juce::String hint;
    juce::String hintText() const override { return hint; }

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

protected:
    void draw(juce::Graphics& g) override;

private:
    juce::String label;
    Kind kind;
    juce::Path icon;
    bool lit = false;
};

/** Base of all controls of a parameter. A control of a layer parameter follows the selected layer. */
class ParamControl : public Control
{
public:
    /** `parameter`: global index; for layer parameters that of layer A. */
    ParamControl(Ui& u, int parameter, const juce::String& label);

    int index() const { return current; }
    const polysub::ParamInfo& info() const { return polysub::paramInfo(current); }
    const juce::String& label() const { return caption; }
    void setLabel(const juce::String& text);
    double position() const { return ui.session.position(current); }
    int choice() const { return ui.session.choice(current); }
    virtual juce::String valueText() const;

    /** Dimmed when this returns false. */
    std::function<bool()> isEffective;

    void refresh() override;
    juce::String statusText() const override;
    void mouseDown(const juce::MouseEvent& e) final;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress& key) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    void setPosition(double x) { ui.session.change(current, x); }
    /** Takes a text as in "Enter value…"; false when it cannot be read. */
    bool enterText(const juce::String& text);
    void setToDefault() { setPosition(info().defaultPosition); }
    /** For keys and the wheel: discrete controls move by whole steps. */
    virtual void nudge(double by);
    /** For the keys Home and End. */
    virtual void goToEnd(bool isLast) { ui.session.nudge(current, isLast ? 1 : 0); }

protected:
    /** A press that is neither a context menu nor a choice for MIDI learn. */
    virtual void pressedAt(const juce::MouseEvent&) {}
    virtual bool canAssign() const { return false; }
    /** Called by refresh() when the value or the layer has changed. */
    virtual void changed() { repaint(); }
    virtual juce::AccessibilityRole role() const { return juce::AccessibilityRole::slider; }

    bool ignorePress = false;

private:
    int base, current;
    juce::String caption;
    double shownPosition = -1;
    juce::String shownText;
};

class Knob : public ParamControl
{
public:
    Knob(Ui& u, int parameter, const juce::String& label, float diameter = 38, KnobShape shape = KnobShape::Normal);

    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void refresh() override;

    /** Another value text than that of the parameter (the host's tempo). */
    std::function<juce::String()> shownValue;
    bool hasRing() const { return knob.hasRing; }
    double ringAmount() const { return knob.ringAmount; }
    int numDots() const { return static_cast<int>(knob.dots.size()) + knob.moreDots; }

protected:
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;
    bool canAssign() const override { return destination != 0; }

private:
    void dragAssignment(double by);
    void endAssignment();

    int destination = 0;
    float size;
    KnobShape knobShape;
    KnobState knob;
    float lastY = 0;
    double dragged = 0;
    bool dragging = false;

    bool assigning = false, slotIsNew = false;
    int slot = -1;
    double amount = 0;
};

/** The horizontal slider of a matrix row. */
class AmountSlider final : public ParamControl
{
public:
    using ParamControl::ParamControl;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

protected:
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;

private:
    float lastX = 0;
    double dragged = 0;
    bool dragging = false;
};

class Toggle : public ParamControl
{
public:
    using ParamControl::ParamControl;
    bool keyPressed(const juce::KeyPress& key) override;

protected:
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;
    juce::AccessibilityRole role() const override { return juce::AccessibilityRole::toggleButton; }
};

/** A waveform button: a switch with an icon. */
class WaveToggle final : public Toggle
{
public:
    WaveToggle(Ui& u, int parameter, const juce::String& label, juce::Path waveIcon);

protected:
    void draw(juce::Graphics& g) override;

private:
    juce::Path icon;
};

/** All values of a CHOICE or SW parameter side by side. */
class MultiSwitch final : public ParamControl
{
public:
    MultiSwitch(Ui& u, int parameter, const juce::String& label, juce::StringArray partNames = {});
    /** Buttons with icons in place of a trough with texts. */
    void setIcons(std::vector<juce::Path> partIcons) { icons = std::move(partIcons); }
    void setSeparateButtons() { separate = true; }
    juce::Rectangle<int> partArea(int part) const;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    juce::String getTooltip() override;

protected:
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;
    juce::AccessibilityRole role() const override { return juce::AccessibilityRole::group; }

private:
    int partAt(juce::Point<int> p) const;
    juce::StringArray names;
    std::vector<juce::Path> icons;
    bool separate = false;
    int hoveredPart = -1;
};

/** A drop-down list, with an optional caption to its left. */
class Selector : public ParamControl
{
public:
    Selector(Ui& u, int parameter, const juce::String& label, int captionWidth = 0);
    /** Other texts for the entries. */
    std::function<juce::String(int)> entryText;
    bool keyPressed(const juce::KeyPress& key) override;
    juce::String entry(int i) const;

protected:
    static constexpr int divider = -1;
    /** The values in the order of the list, with `divider` between groups. */
    virtual std::vector<int> listed() const;
    /** The value that is shown and ticked. */
    virtual int shownChoice() const { return choice(); }
    void openList();
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;
    juce::AccessibilityRole role() const override { return juce::AccessibilityRole::comboBox; }

private:
    int captionWidth;
};

/** The modes the filter style can play: those of the reference, a divider, the others. A mode that the style
    does not have is kept; the closest one is shown and ticked in its place (R-E9). */
class FilterModeSelector final : public Selector
{
public:
    using Selector::Selector;
    juce::String valueText() const override { return entry(shownChoice()); }
    juce::String statusText() const override;
    void nudge(double by) override;
    void goToEnd(bool isLast) override;

protected:
    std::vector<int> listed() const override;
    int shownChoice() const override;

private:
    std::vector<int> playable() const;
};

/** The filled accent button with the label of the style; opens the chooser (R-U9). */
class CharacterSelector final : public ParamControl
{
public:
    CharacterSelector(Ui& u, int parameter, const juce::String& stage);
    juce::String statusText() const override;
    juce::String hintText() const override { return "Click to choose one of nine characters"; }
    bool keyPressed(const juce::KeyPress& key) override;
    const juce::String& stageName() const { return stage; }
    void openChooser();

protected:
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;
    void changed() override;
    juce::AccessibilityRole role() const override { return juce::AccessibilityRole::button; }

private:
    juce::String stage;
};

/** "Curve: Cubic"; opens the Fader curve dialog (§5.12). */
class CurveButton final : public ParamControl
{
public:
    CurveButton(Ui& u, int curveParameter, int depthParameter, const juce::String& prefix);
    juce::String buttonText() const { return prefix + valueText(); }
    bool keyPressed(const juce::KeyPress& key) override;

protected:
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;
    juce::AccessibilityRole role() const override { return juce::AccessibilityRole::button; }

private:
    int depthLocal;
    juce::String prefix;
};

/** Text that only shows something. */
class Caption final : public juce::Component
{
public:
    Caption(Ui& u, const juce::String& text, Weight weight, float size, bool isSecondary = true,
            juce::Justification justification = juce::Justification::centredLeft);
    void setText(const juce::String& newText);
    const juce::String& text() const { return words; }
    void setColour(juce::Colour c);
    void paint(juce::Graphics& g) override;

private:
    Ui& ui;
    juce::String words;
    Weight weight;
    float size;
    juce::Colour colour;
    juce::Justification justification;
};

/** A text field in the look of the theme. */
std::unique_ptr<juce::TextEditor> makeTextField(Ui& ui, const juce::String& name, int maximumLength);

/** A panel with a rounded background. */
class Panel : public juce::Component
{
public:
    explicit Panel(Ui& u) : ui(u) { setInterceptsMouseClicks(false, true); }
    void paint(juce::Graphics& g) override { ui.look->panel(g, getLocalBounds().toFloat()); }

protected:
    Ui& ui;
};

/** Icons of the waveforms: Sawtooth, Pulse, Triangle, Sine, Saw down, Square, Random, Noise, Sample. */
enum class Wave
{
    SawUp,
    Pulse,
    Triangle,
    Sine,
    SawDown,
    Square,
    Random,
    Noise,
    Sample
};
juce::Path waveIcon(Wave wave);

/** Walks over all controls below a component. */
template <typename F>
void forEachControl(juce::Component& root, F&& f)
{
    for (auto* child : root.getChildren())
    {
        if (auto* control = dynamic_cast<Control*>(child))
            f(*control);
        forEachControl(*child, f);
    }
}
