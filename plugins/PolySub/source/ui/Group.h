#pragma once

// A part of a view: owns its controls and drawings and refreshes what is visible.

#include "Drawings.h"

class Group : public juce::Component
{
public:
    explicit Group(Ui& u, bool hasPanel = true) : ui(u), isPanel(hasPanel)
    {
        setWantsKeyboardFocus(false);
        setFocusContainerType(FocusContainerType::none);
    }

    void paint(juce::Graphics& g) override
    {
        if (isPanel)
            ui.look->panel(g, getLocalBounds().toFloat());
    }

    /** A click on empty space ends assign mode and learning (F-6, F-8). */
    void mouseDown(const juce::MouseEvent&) override
    {
        if (ui.assignSource() != 0)
            ui.setAssignSource(0);
        ui.session.cancelLearning();
    }

    /** Reads everything again that is on the screen. */
    virtual void refresh()
    {
        for (auto* c : controls)
            if (c->isVisible())
                c->refresh();
        for (auto* d : drawings)
            if (d->isVisible())
                d->refresh();
        for (auto* t : tracks)
            t->refreshAll();
        for (auto* group : groups)
            if (group->isVisible())
                group->refresh();
    }

protected:
    template <typename C>
    C& keep(std::unique_ptr<C> component, juce::Rectangle<int> bounds)
    {
        auto& c = *component;
        c.setBounds(bounds);
        addAndMakeVisible(c);
        if constexpr (std::is_base_of_v<Control, C>)
            controls.push_back(&c);
        else if constexpr (std::is_same_v<TrackView, C>)
            tracks.push_back(&c);
        else if constexpr (std::is_base_of_v<Drawing, C>)
            drawings.push_back(&c);
        else if constexpr (std::is_base_of_v<Group, C>)
            groups.push_back(&c);
        parts.push_back(std::move(component));
        return c;
    }

    /** For parts that refresh themselves. */
    void keepOther(std::unique_ptr<juce::Component> component, juce::Rectangle<int> bounds)
    {
        component->setBounds(bounds);
        addAndMakeVisible(*component);
        parts.push_back(std::move(component));
    }

    // A local index means a parameter of the selected layer. See added() for those behind the first release, patch() for the others.
    Knob& knob(int parameter, const juce::String& label, int x, int y, int width = 52, float diameter = 38)
    {
        const int height = width < 60 ? 70 : 76;
        return keep(std::make_unique<Knob>(ui, parameter, label, diameter), { x, y, width, height });
    }
    /** The larger knobs of the tab area. */
    Knob& wideKnob(int parameter, const juce::String& label, int x, int y) { return knob(parameter, label, x, y, 72, 44); }
    Toggle& toggle(int parameter, const juce::String& label, juce::Rectangle<int> area)
    {
        return keep(std::make_unique<Toggle>(ui, parameter, label), area);
    }
    MultiSwitch& multiSwitch(int parameter, const juce::String& label, juce::Rectangle<int> area, juce::StringArray names = {})
    {
        return keep(std::make_unique<MultiSwitch>(ui, parameter, label, std::move(names)), area);
    }
    Selector& selector(int parameter, const juce::String& label, juce::Rectangle<int> area, int captionWidth = 0)
    {
        auto& s = keep(std::make_unique<Selector>(ui, parameter, label, captionWidth), area);
        if (captionWidth == 0)
            s.setTooltip(label);
        return s;
    }
    Caption& caption(const juce::String& text, juce::Rectangle<int> area, bool isSecondary = true,
                     juce::Justification justification = juce::Justification::centredLeft)
    {
        return keep(std::make_unique<Caption>(ui, text, Weight::Regular, ui.theme.noteSize, isSecondary, justification), area);
    }
    Caption& heading(const juce::String& text, juce::Rectangle<int> area)
    {
        return keep(std::make_unique<Caption>(ui, text, Weight::SemiBold, ui.theme.headingSize, false), area);
    }
    ActionButton& button(const juce::String& text, juce::Rectangle<int> area, std::function<void()> action,
                         ActionButton::Kind kind = ActionButton::Kind::Plain)
    {
        return keep(std::make_unique<ActionButton>(ui, text, std::move(action), kind), area);
    }

    /** For the makers of controls above: a layer parameter that came after the first release. Its local index alone is
        the number of another parameter. */
    static constexpr int added(int local) { return polysub::layerParam(0, local); }
    static constexpr int patch(int local) { return polysub::patchParam(local); }
    bool isOn(int local) const { return ui.session.choice(ui.at(local)) != 0; }
    int choice(int local) const { return ui.session.choice(ui.at(local)); }

    Ui& ui;

private:
    bool isPanel;
    std::vector<std::unique_ptr<juce::Component>> parts;
    std::vector<Control*> controls;
    std::vector<Drawing*> drawings;
    std::vector<TrackView*> tracks;
    std::vector<Group*> groups;
};
