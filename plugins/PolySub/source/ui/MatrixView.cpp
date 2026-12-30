#include "MatrixView.h"

#include "Styles.h"

using namespace polysub;

class MatrixView::Row final : public Group
{
public:
    Row(Ui& u, int slot) : Group(u, false), n(slot)
    {
        const auto mx = [this](lp::SlotField f) { return lp::mx(n, f); };
        const auto text = [](const std::vector<std::string>& labels)
        { return [&labels](int i) { return i == 0 ? juce::String::fromUTF8("\xe2\x80\x94") : toJuce(labels[static_cast<size_t>(i)]); }; };
        caption(juce::String(n + 1), { 0, 0, 22, 26 }, true, juce::Justification::centredRight);
        source = &selector(mx(lp::SlotSrc), "Source", { 46, 0, 150, 26 });
        source->entryText = text(sourceLabels());
        selector(mx(lp::SlotDst), "Destination", { 204, 0, 180, 26 }).entryText = text(destinationLabels());
        keep(std::make_unique<AmountSlider>(ui, mx(lp::SlotAmt), "Amount"), { 394, 0, 190, 26 });
        amount = &caption({}, { 592, 0, 100, 26 }, false);
        selector(mx(lp::SlotCurve), "Curve", { 698, 0, 92, 26 });
        button("Clear", { 798, 0, 54, 26 },
               [this]
               {
                   ui.session.beginGesture();
                   for (const auto f : { lp::SlotSrc, lp::SlotDst, lp::SlotAmt, lp::SlotCurve })
                       ui.session.change(ui.at(lp::mx(n, f)), paramInfo(lp::mx(n, f)).defaultPosition);
                   ui.session.endGesture();
               })
            .setAccessibleName("Clear slot " + juce::String(n + 1));
    }
    void paint(juce::Graphics& g) override
    {
        if (const int s = choice(lp::mx(n, lp::SlotSrc)); s != SrcNone)
            ui.look->sourceDot(g, { 34, 13 }, 1.8f * ui.theme.dotSize, ui.theme.source[static_cast<size_t>(s)]);
    }
    void refresh() override
    {
        const int s = choice(lp::mx(n, lp::SlotSrc));
        setAlpha(s == SrcNone ? ui.theme.unusedRow : 1.0f);
        const int parameter = ui.at(lp::mx(n, lp::SlotAmt));
        amount->setText(toJuce(valueText(parameter, ui.session.position(parameter), ui.session.values())));
        if (s != shownSource)
        {
            shownSource = s;
            repaint();
        }
        Group::refresh();
    }
    Selector* source;

private:
    int n, shownSource = -1;
    Caption* amount;
};

namespace
{
/** The list "Set on the panel": one line per connection. */
class PanelList final : public Group
{
public:
    explicit PanelList(Ui& u) : Group(u, false)
    {
        for (int i = 0; i < mostEntries; ++i)
        {
            auto& line = keep(std::make_unique<Line>(ui), { 0, 25 * i, 324, 25 });
            line.setVisible(false);
            lines.push_back(&line);
        }
        empty = &caption("No panel modulation is active.", { 0, 0, 324, 26 });
    }
    void show(const std::vector<MatrixView::PanelEntry>& entries)
    {
        empty->setVisible(entries.empty());
        for (size_t i = 0; i < lines.size(); ++i)
        {
            const bool isUsed = i < entries.size();
            lines[i]->setVisible(isUsed);
            if (isUsed)
                lines[i]->set(entries[i]);
        }
    }

private:
    static constexpr int mostEntries = 24;

    class Line final : public Control
    {
    public:
        explicit Line(Ui& u) : Control(u) {}
        void set(const MatrixView::PanelEntry& e)
        {
            if (entry.local == e.local && entry.text == e.text)
                return;
            entry = e;
            setAccessibleName(e.text);
            repaint();
        }
        void mouseUp(const juce::MouseEvent& e) override
        {
            if (getLocalBounds().contains(e.getPosition()))
                go();
        }
        bool keyPressed(const juce::KeyPress& key) override
        {
            if (key != juce::KeyPress::returnKey && key != juce::KeyPress::spaceKey)
                return false;
            go();
            return true;
        }
        std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
        {
            return std::make_unique<juce::AccessibilityHandler>(*this, juce::AccessibilityRole::hyperlink,
                                                                juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, [this] { go(); }));
        }

    protected:
        void draw(juce::Graphics& g) override
        {
            const auto& t = ui.theme;
            if (isMouseOver())
            {
                g.setColour(t.chip);
                g.fillRoundedRectangle(area(), t.controlRadius);
            }
            g.setColour(t.text);
            g.setFont(t.font(Weight::Regular, t.valueSize));
            g.drawText(entry.text, area().reduced(6, 0), juce::Justification::centredLeft, true);
            if (showsFocus)
                look().focusRing(g, area());
        }

    private:
        void go() { ui.showParameter(ui.at(entry.local)); }
        MatrixView::PanelEntry entry { -1, {} };
    };

    std::vector<Line*> lines;
    Caption* empty;
};
} // namespace

MatrixView::MatrixView(Ui& u) : Group(u, false)
{
    class SlotsPanel final : public Group
    {
    public:
        using Group::Group;
        using Group::caption;
        using Group::keep;
    };
    auto& slots = keep(std::make_unique<SlotsPanel>(ui), { 16, 12, 884, 692 });
    slots.keep(std::make_unique<Caption>(ui, "Modulation matrix", Weight::SemiBold, ui.theme.viewTitleSize, false), { 16, 10, 170, 28 });
    count = &slots.caption({}, { 190, 12, 200, 26 });
    const std::pair<int, const char*> titles[] = { { 62, "Source" }, { 220, "Destination" }, { 410, "Amount" }, { 714, "Curve" } };
    for (const auto& [x, title] : titles)
        slots.caption(title, { x, 42, 120, 18 });
    for (int n = 0; n < numSlots; ++n)
        rows[static_cast<size_t>(n)] = &slots.keep(std::make_unique<Row>(ui, n), { 16, 62 + 31 * n, 852, 26 });

    auto& panel = keep(std::make_unique<SlotsPanel>(ui), { 912, 12, 352, 692 });
    panel.keep(std::make_unique<Caption>(ui, "Set on the panel", Weight::SemiBold, ui.theme.viewTitleSize, false), { 14, 10, 300, 28 });
    panel.caption("Connections made with the knobs of the Sound view. Click one to go there.", { 14, 40, 324, 34 });
    list = &panel.keep(std::make_unique<PanelList>(ui), { 14, 82, 324, 604 });
}

juce::String MatrixView::countText() const
{
    int used = 0;
    for (int n = 0; n < numSlots; ++n)
        used += choice(lp::mx(n, lp::SlotSrc)) != SrcNone ? 1 : 0;
    return juce::String(used) + " of 20 in use";
}

std::vector<MatrixView::PanelEntry> MatrixView::panelEntries() const
{
    std::vector<PanelEntry> entries;
    auto& s = ui.session;
    // `peak`: 0 for a source that swings both ways, the highest value of one that only pushes upwards; -1 for all others.
    const auto add = [&](int local, const juce::String& source, const juce::String& destination, double peak = -1)
    {
        const int index = ui.at(local);
        if (juce::exactlyEqual(s.value(index), 0.0))
            return;
        const int curve = paramInfo(index).curveParam;
        auto text = source + " " + toJuce(arrow) + " " + destination + ", ";
        if (peak > 0)
            text += "0 to +" + toJuce(curve >= 0 ? depthText(index, s.position(index), s.values(), peak) : number3(100 * peak * s.value(index)) + " %");
        else
            text += (peak == 0 ? toJuce(plusMinus) : juce::String()) + toJuce(valueText(index, s.position(index), s.values()));
        if (curve >= 0)
            text += " (" + toJuce(curveLabels()[static_cast<size_t>(s.choice(curve))]) + ")";
        entries.push_back({ local, text });
    };
    const auto peakOf = [this](int lfo) { return lfoPeak(choice(lp::lfo(lfo, lp::LfoStyle)), choice(lp::lfo(lfo, lp::LfoWave))); };
    const auto widthPeak = [&](int oscillator, int lfo) { return oscStyle(choice(lp::osc(oscillator, lp::OscStyle))).lfoWidens ? 1.0 : peakOf(lfo); };
    add(lp::oscLfoDepth, "LFO 1", "Pitch", peakOf(0));
    add(lp::oscEnvDepth, "Env 1", "Pitch");
    constexpr const char* pwmSources[] = { "", "LFO 1", "LFO 2", "Env 1" };
    for (int n = 0; n < 3; ++n)
        if (const int source = choice(lp::osc(n, lp::OscPwmSrc)); source > 0 && isOn(lp::osc(n, lp::OscPulse)))
            add(lp::osc(n, lp::OscPwmDepth), pwmSources[source], "Osc " + juce::String(n + 1) + " pulse width",
                source == 3 ? -1.0 : widthPeak(n, source - 1));
    juce::StringArray targets;
    for (const auto& [parameter, name] : { std::pair { lp::xmodToOsc1, "Osc 1 pitch" }, { lp::xmodToOsc2, "Osc 2 pitch" }, { lp::xmodToPw1, "Osc 1 pulse width" }, { lp::xmodToPw2, "Osc 2 pulse width" }, { lp::xmodToFlt, "Cutoff" } })
        if (isOn(parameter))
            targets.add(name);
    if (!targets.isEmpty())
    {
        add(lp::xmodOscAmt, isOn(lp::xmodSrc) ? "Osc 3" : "Osc 2", targets.joinIntoString(", "));
        add(lp::xmodEnvAmt, "Env 1", targets.joinIntoString(", "));
    }
    add(lp::fltEnvAmt, isOn(lp::fltEnvSrc) ? "Env 2" : "Env 1", "Cutoff");
    add(lp::fltLfoDepth, "LFO 1", "Cutoff", peakOf(0));
    add(lp::fltKeyTrack, "Key", "Cutoff");
    add(lp::fltVelAmt, "Velocity", "Cutoff");
    add(lp::ampLfoDepth, "LFO 1", "Level", 0);
    add(lp::ampVelAmt, "Velocity", "Level");
    add(lp::vibDepth, "Vibrato", "Pitch", 0);
    add(lp::vibWheel, "Mod wheel", "Vibrato", 0);
    add(lp::vibPress, "Pressure", "Vibrato", 0);
    add(lp::bendFlt, "Bend", "Cutoff");
    add(lp::pressCutoff, "Pressure", "Cutoff");
    add(lp::pressLevel, "Pressure", "Level");
    add(lp::kbdBrillLow, "Low keys", "Cutoff");
    add(lp::kbdBrillHigh, "High keys", "Cutoff");
    add(lp::kbdLevelLow, "Low keys", "Level");
    add(lp::kbdLevelHigh, "High keys", "Level");
    return entries;
}

void MatrixView::refresh()
{
    count->setText(countText());
    static_cast<PanelList*>(list)->show(panelEntries());
    Group::refresh();
}

void MatrixView::focusSlot(int slot)
{
    if (auto* s = rows[static_cast<size_t>(slot)]->source; s->isShowing())
        s->grabKeyboardFocus();
}
