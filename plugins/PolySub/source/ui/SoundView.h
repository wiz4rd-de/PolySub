#pragma once

// §5.3

#include "Group.h"

class SourceChip final : public Control
{
public:
    SourceChip(Ui& u, int modulationSource);
    int source() const { return shown; }
    int count() const { return used; }
    void setSource(int newSource);
    void refresh() override;
    void mouseDown(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    /** Called after the chip has started assign mode. */
    std::function<void()> onPicked;

protected:
    void draw(juce::Graphics& g) override;

private:
    void pick();
    void showSlots();
    int shown, used = 0;
};

/** The row under the tab area. */
class ModulationStrip final : public Group
{
public:
    explicit ModulationStrip(Ui& u);
    void refresh() override;
    static constexpr int maxChips = 12;
    std::vector<int> visibleSources() const;
    std::vector<int> remainingSources() const;
    void showMore();

private:
    std::vector<SourceChip*> chips;
    ActionButton* more = nullptr;
    int columns = 0;
};

class SoundView final : public Group
{
public:
    explicit SoundView(Ui& u);
    void refresh() override;

    enum Tab
    {
        Envelopes,
        Lfos,
        Effects,
        CrossMod,
        Perform,
        VoiceTab,
        Modifiers,
        numTabs
    };
    void showTab(int tab);
    void showPage(int page);
    /** "Characters: All Jupiter-8" */
    juce::String characterText() const;
    /** Opens the tab, the page or the routing switches that hold a parameter. The control, or null. */
    ParamControl* reveal(int local);

private:
    void applyDisplay();

    Caption* characters = nullptr;
    std::array<ActionButton*, 9> setAll {};
    Group* oscillators = nullptr;
    std::array<ActionButton*, numTabs> tabs {};
    std::array<ActionButton*, 3> pages {};
    std::array<Group*, polysub::numEnvs> envelopes {};
    std::array<Group*, polysub::numLfos> lfos {};
    std::array<Group*, numTabs> tabGroups {}; ///< null for envelopes and LFOs
};
