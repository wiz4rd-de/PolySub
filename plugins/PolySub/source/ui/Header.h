#pragma once

// §5.1: header and status line.

#include "Group.h"

class Header final : public Group
{
public:
    explicit Header(Ui& u);
    void refresh() override;
    /** Meters; `elapsed`: seconds since the last call. */
    void refreshMeters(double elapsed);
    void paint(juce::Graphics& g) override;

    juce::String patchName() const;
    void showMainMenu();
    void step(int direction);

private:
    class Meters;
    void exportPreset();
    void chooseImport();

    std::array<ActionButton*, 3> views {};
    ActionButton *name, *undo, *redo, *menu;
    std::array<ActionButton*, 2> layers {};
    Knob *split, *balance;
    Meters* meters;
    std::unique_ptr<juce::FileChooser> chooser;
};

class StatusLine final : public juce::Component
{
public:
    explicit StatusLine(Ui& u) : ui(u) { setInterceptsMouseClicks(false, false); }
    void refresh();
    void paint(juce::Graphics& g) override;
    const juce::String& leftText() const { return left; }
    const juce::String& rightText() const { return right; }

private:
    Ui& ui;
    juce::String left, right;
};
