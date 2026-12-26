#pragma once

// §5.4

#include "Group.h"

class MatrixView final : public Group
{
public:
    explicit MatrixView(Ui& u);
    void refresh() override;
    void focusSlot(int slot);
    juce::String countText() const;

    /** One connection made with a knob of the Sound view. */
    struct PanelEntry
    {
        int local;
        juce::String text;
    };
    std::vector<PanelEntry> panelEntries() const;

private:
    class Row;
    Caption* count = nullptr;
    std::array<Row*, polysub::numSlots> rows {};
    Group* list = nullptr;
};
