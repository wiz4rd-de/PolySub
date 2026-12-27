#pragma once

// What all parts of the interface share: the session, the look, the status line, assign mode and the
// popups. One per editor.

#include "../Session.h"
#include "Look.h"

#include <functional>
#include <memory>
#include <vector>

class Overlay;
class ParamControl;

struct MenuItem
{
    juce::String text;
    std::function<void()> action;
    bool isTicked = false;
    bool isHeader = false; ///< shown, but nothing to pick
    juce::Colour dot = {};
    bool isDivider = false;

    static MenuItem divider() { return { {}, nullptr, false, true, {}, true }; }
};

/** Something that has a text for the status line while the pointer is on it or it has the focus. */
class StatusSource
{
public:
    virtual ~StatusSource() = default;
    virtual juce::String statusText() const { return {}; }
    virtual juce::String hintText() const { return {}; }
};

class Ui
{
public:
    Ui(PolySubAudioProcessor& processor, juce::Component& canvas);
    ~Ui();

    PolySubAudioProcessor& processor;
    Session& session;
    const Theme& theme;
    std::unique_ptr<Look> look;
    juce::Component& canvas; ///< 1280 x 800

    ParameterStore& values() { return session.values(); }
    int layer() const { return session.layer(); }
    /** Global index of a parameter of the selected layer. */
    int at(int local) const { return polysub::layerParam(session.layer(), local); }

    // ---- Popups -----------------------------------------------------------------------------------------------
    Overlay& open(std::unique_ptr<Overlay> overlay);
    /** Closes this overlay and everything above it. */
    void close(Overlay& overlay);
    void closeAll();
    Overlay* top() const;
    /** A list next to `area` (canvas coordinates). */
    void showMenu(juce::Rectangle<int> area, std::vector<MenuItem> items, const juce::String& title);
    void showMessage(const juce::String& text);
    void ask(const juce::String& text, const juce::String& button, std::function<void()> action);
    void showControlMenu(ParamControl& control);
    void enterValue(ParamControl& control);
    void openCurveDialog(int depthParameter);
    void openCharacterChooser(int local, const juce::String& stage);

    // ---- Presets, with their messages ------------------------------------------------------------------------
    void loadPreset(const PresetEntry& entry);
    void importPreset(const juce::File& file);
    void openSaveDialog();

    // ---- Assign mode (F-6) -------------------------------------------------------------------------------------
    int assignSource() const { return source; }
    void setAssignSource(int newSource);
    /** The first slot of the selected layer with this source and destination, or -1. */
    int findSlot(int slotSource, int destination) const;
    int findFreeSlot() const;
    int countSlots(int slotSource) const;
    /** Opens the Matrix view with the first free slot preset to this destination. */
    void addModulation(int destination);
    juce::String assignText; ///< during a drag

    // ---- Set by the editor -------------------------------------------------------------------------------------
    std::function<void(View)> showView;
    std::function<void(int)> showSlot;      ///< goes to a row of the Matrix view
    std::function<void(int)> showParameter; ///< goes to the control of a parameter on the Sound view
    std::function<void()> searchPresets;
    std::function<void()> showMidiDialog, showSettingsDialog, showTuningDialog, showAboutDialog;

    // ---- Status line and pulse ---------------------------------------------------------------------------------
    juce::Component::SafePointer<juce::Component> pointed; ///< under the pointer
    StatusSource* addressed() const;
    bool usesKeyboard = false; ///< the last step was a Tab key and not a click: the focus is shown
    float pulse = 0; ///< 0..1, moves while something is learning
    /** Deletes closed popups; called by the timer of the editor. */
    void sweep();

private:
    int source = 0;
    std::vector<std::unique_ptr<Overlay>> overlays, closed;
    void showResult(polysub::PresetResult result, const juce::String& fileName);
};
