#pragma once

// §5.2

#include "Group.h"

/** Search, chips and the list of presets. */
class Browser final : public Group, private juce::ListBoxModel
{
public:
    explicit Browser(Ui& u);
    ~Browser() override;
    void refresh() override;
    void focusSearch();

    juce::TextEditor& searchField() { return *search; }
    juce::ListBox& listBox() { return list; }
    /** The texts of a row: name, category, characters, F or U. */
    juce::StringArray rowTexts(int row);
    int numPresets() const { return static_cast<int>(rows.size()); }
    juce::String emptyText() const;
    /** Where a picked preset goes (F-2); empty as long as there is one layer only. */
    juce::String targetText() const;

private:
    int getNumRows() override { return static_cast<int>(rows.size()) + notes.size(); }
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool isSelected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent& e) override;
    void returnKeyPressed(int row) override { load(row); }
    juce::String getTooltipForRow(int row) override;
    juce::String getNameForRow(int row) override { return rowTexts(row).joinIntoString(", "); }
    void load(int row);
    void showRowMenu(int row, juce::Rectangle<int> area);
    bool keyPressed(const juce::KeyPress& key) override;
    const PresetEntry* entry(int row);

    juce::TextEditor* search = nullptr;
    std::vector<ActionButton*> categories;
    ActionButton *factory = nullptr, *user = nullptr;
    juce::ListBox list;
    Caption *empty = nullptr, *target = nullptr;
    std::vector<int> rows;
    juce::StringArray notes, noteTips;
    std::uint32_t shownRevision = 0;
    PatchOrigin shownOrigin;
    bool isStale = true;
};

class KeyboardPart;

class PlayView final : public Group
{
public:
    explicit PlayView(Ui& u);
    ~PlayView() override;
    void refresh() override;
    /** Pressed keys, wheel and the arpeggiator's drawing. */
    void refreshLive();
    Browser& browser() { return *presets; }

    /** "Osc 1", "J8" and so on, eight pairs. */
    std::vector<std::pair<juce::String, juce::String>> layerSummary() const;

private:
    class Centre;
    class ArpColumn;
    Browser* presets;
    Centre* centre;
    ArpColumn* arp;
    KeyboardPart* keyboard;
};

/** 61 keys, bend and mod strips, Hold. */
class KeyboardPart final : public Group
{
public:
    explicit KeyboardPart(Ui& u);
    void refreshLive();
    class Keys;
    class Strip;

private:
    Keys* keys;
    Strip *bend, *mod;
    ActionButton* hold;
};

class KeyboardPart::Keys final : public Control
{
public:
    static constexpr int lowest = 36, highest = 96;
    explicit Keys(Ui& u);
    ~Keys() override;
    juce::Rectangle<float> keyArea(int key) const;
    int keyAt(juce::Point<float> p) const;
    void refreshLive();
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;
    void focusLost(FocusChangeType cause) override;
    int octave() const { return firstNote; }

protected:
    void draw(juce::Graphics& g) override;

private:
    void press(int key, float y);
    void releaseMouseKey();
    void releaseComputerKeys();
    bool isShownPressed(int key) const;

    int mouseKey = -1;
    int firstNote = 60; ///< the note of the key A
    std::array<int, 13> computerKeys {};
    std::array<std::uint64_t, 2> shown {};
};

/** Pitch bend, which springs back, or the mod wheel, which stays. */
class KeyboardPart::Strip final : public Control
{
public:
    Strip(Ui& u, bool isBend);
    void refreshLive();
    void mouseDown(const juce::MouseEvent& e) override { mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;
    juce::String statusText() const override;
    double value() const { return position; }

protected:
    void draw(juce::Graphics& g) override;

private:
    void set(double x);
    bool isBend;
    double position;
    int lastReceived = -1;
};
