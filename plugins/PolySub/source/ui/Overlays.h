#pragma once

// Popups inside the editor: lists, dialogs, messages, the character chooser and the fader curves.

#include "Controls.h"

/** Covers the whole editor; a click outside of the box closes it. */
class Overlay : public juce::Component
{
public:
    Overlay(Ui& u, const juce::String& title, bool isDialog = true);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void close() { ui.close(*this); }
    virtual void refresh();
    /** Called when Escape or a click outside closes it. */
    std::function<void()> onDismiss;
    juce::Rectangle<int> box() const { return boxArea; }
    /** Gets the focus back when the overlay closes. */
    juce::Component::SafePointer<juce::Component> focusBefore;
    /** The component that gets the focus when the overlay opens. */
    virtual juce::Component* firstFocus() { return nullptr; }

protected:
    void setBox(int width, int height);
    void setBox(juce::Rectangle<int> area) { boxArea = area; }
    template <typename C>
    C& keep(std::unique_ptr<C> component)
    {
        auto& c = *component;
        addAndMakeVisible(c);
        parts.push_back(std::move(component));
        return c;
    }
    /** Title at the top left and Close at the top right. */
    void addTitleRow(bool hasClose = true);
    void dismiss();

    Ui& ui;
    juce::Rectangle<int> boxArea;
    juce::String titleText;
    std::vector<std::unique_ptr<juce::Component>> parts;
    Caption* titleCaption = nullptr;

private:
    bool dialog;
};

/** A list of commands or values. Long lists use several columns. */
class MenuList final : public Overlay
{
public:
    MenuList(Ui& u, juce::Rectangle<int> next, std::vector<MenuItem> menuItems, const juce::String& title);
    void paint(juce::Graphics& g) override;
    bool keyPressed(const juce::KeyPress& key) override;

    const std::vector<MenuItem>& items() const { return list; }
    juce::Component& itemComponent(int i) { return *parts[static_cast<size_t>(i)]; }
    void pick(int i);

private:
    class Item;
    void highlight(int i);
    void step(int by);

    std::vector<MenuItem> list;
    int rows = 1, highlighted = -1;
};

/** A text with OK, or with an action and Cancel (§5.9). */
class MessageBox final : public Overlay
{
public:
    MessageBox(Ui& u, const juce::String& text, const juce::String& button, std::function<void()> action);
    juce::Component* firstFocus() override { return buttons.front(); }
    const juce::String& message() const { return words; }

private:
    juce::String words;
    std::vector<ActionButton*> buttons;
};

class ValueEntry final : public Overlay
{
public:
    ValueEntry(Ui& u, ParamControl& control);
    juce::Component* firstFocus() override { return field; }
    juce::TextEditor& editor() { return *field; }

private:
    juce::TextEditor* field;
};

/** §5.5 */
class CharacterChooser final : public Overlay
{
public:
    CharacterChooser(Ui& u, int local, const juce::String& stage);
    void refresh() override;
    juce::Component* firstFocus() override;

    class Card;
    const std::vector<Card*>& cardList() const { return cards; }
    const juce::String& title() const { return titleText; }
    static constexpr const char* footer = "A character changes how this block behaves. All control positions stay as they are.";

private:
    int parameter;
    std::vector<Card*> cards;
};

class CharacterChooser::Card final : public Control
{
public:
    Card(Ui& u, int local, int cardStyle, std::function<void()> choose);
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    juce::String sentence() const;
    juce::String facts() const;
    bool hasDrawing() const { return stageKind != Kind::Oscillator; }
    /** The curve of the drawing inside the given size, for the filter in the scale of §5.3. */
    juce::Path drawing(juce::Rectangle<float> size) const;
    const int style;

protected:
    void draw(juce::Graphics& g) override;

private:
    enum class Kind
    {
        Oscillator,
        Filter,
        Envelope,
        Lfo
    };
    Kind stageKind = Kind::Oscillator;
    int stageNumber = 0;
    int stageParameter;
    std::function<void()> onChoose;
};

/** §5.12 */
class CurveDialog final : public Overlay
{
public:
    CurveDialog(Ui& u, int depthParameter);
    void refresh() override;
    juce::Component* firstFocus() override;
    juce::String line() const;
    /** The depth of a curve at the control's current position. */
    juce::String depthText(int curve) const;
    class CurveCard;
    const std::vector<CurveCard*>& cardList() const { return cards; }

private:
    /** Carries the ID of the curve parameter when no button on the panel has it (vibrato). */
    std::unique_ptr<juce::Component> group;
    int depth, curveParameter;
    std::vector<CurveCard*> cards;
    Caption* note = nullptr;
};

class CurveDialog::CurveCard final : public Control
{
public:
    CurveCard(Ui& u, CurveDialog& d, int cardCurve);
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    const int curve;

protected:
    void draw(juce::Graphics& g) override;

private:
    CurveDialog& dialog;
};

/** §5.6, also for renaming (F-12). */
class SaveDialog final : public Overlay
{
public:
    /** `renamed`: the preset to rename, or null to save the current patch. */
    SaveDialog(Ui& u, const PresetEntry* renamed);
    juce::Component* firstFocus() override { return nameField; }
    void refresh() override;

private:
    void save(bool replace);
    PresetEntry entry;
    bool renames;
    juce::TextEditor* nameField = nullptr;
    juce::TextEditor* authorField = nullptr;
    juce::TextEditor* commentField = nullptr;
    ActionButton* categoryButton = nullptr;
    ActionButton* saveButton = nullptr;
};

/** §5.7 */
class SettingsDialog final : public Overlay
{
public:
    explicit SettingsDialog(Ui& u);
    void refresh() override;

private:
    struct Row
    {
        std::vector<ActionButton*> buttons;
        std::function<int(const Settings&)> chosen;
    };
    void addRow(const juce::String& name, const juce::StringArray& values, std::function<int(const Settings&)> chosen,
                std::function<void(Settings&, int)> choose);
    std::vector<Row> rows;
    class TuneKnob;
    TuneKnob* tune = nullptr;
    int nextY = 0;
};

/** §5.8 */
class MidiDialog final : public Overlay
{
public:
    explicit MidiDialog(Ui& u);
    void refresh() override;
    int numRows() const { return static_cast<int>(controllers.size()); }

private:
    void rebuild();
    std::vector<int> controllers; ///< the rows
    std::vector<int> parameters;
    std::unique_ptr<juce::Component> table;
    juce::Viewport viewport;
    std::vector<std::unique_ptr<juce::Component>> cells;
    std::vector<Caption*> lastValues;
    ActionButton* learnButton = nullptr;
};

/** §5.10 */
class TuningDialog final : public Overlay
{
public:
    explicit TuningDialog(Ui& u);
    void refresh() override;

private:
    Caption* masterTune = nullptr;
};

class AboutDialog final : public Overlay
{
public:
    explicit AboutDialog(Ui& u);
    static juce::String text();
};
