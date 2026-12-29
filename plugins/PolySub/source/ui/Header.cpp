#include "Header.h"

#include "Patch.h"

#include <cmath>

using namespace polysub;

namespace
{
juce::Path linesOf(std::initializer_list<std::initializer_list<juce::Point<float>>> strokes)
{
    juce::Path p;
    for (const auto& stroke : strokes)
    {
        bool isFirst = true;
        for (const auto& q : stroke)
        {
            if (isFirst)
                p.startNewSubPath(q);
            else
                p.lineTo(q);
            isFirst = false;
        }
    }
    return p;
}

juce::Path undoIcon(bool isRedo)
{
    juce::Path p;
    p.startNewSubPath(5, 0);
    p.lineTo(0, 4);
    p.lineTo(5, 8);
    p.startNewSubPath(0, 4);
    p.lineTo(10, 4);
    p.addArc(5, 4, 10, 10, 0, juce::MathConstants<float>::pi);
    p.lineTo(5, 14);
    if (isRedo)
        p.applyTransform(juce::AffineTransform::scale(-1, 1));
    return p;
}

juce::String withDots(const char* text) { return juce::String(text) + juce::String::fromUTF8("\xe2\x80\xa6"); }
} // namespace

// ================================================================================================
// Meters
// ================================================================================================

class Header::Meters final : public juce::Component
{
public:
    explicit Meters(Ui& u) : ui(u)
    {
        setInterceptsMouseClicks(false, false);
        setTitle("Meters");
    }

    void update(double elapsed)
    {
        auto& m = ui.processor.monitor;
        Shown now = shown;
        now.voices = m.voices.load(std::memory_order_relaxed);
        now.load = juce::roundToInt(100.0f * m.load.load(std::memory_order_relaxed));
        if (const auto count = m.midiCount.load(std::memory_order_relaxed); count != midiCount)
        {
            midiCount = count;
            midiTime = 0.1;
        }
        else
            midiTime -= elapsed;
        now.midi = midiTime > 0;
        limitTime = m.limited.exchange(false, std::memory_order_relaxed) ? 2.0 : limitTime - elapsed;
        now.limited = limitTime > 0;
        for (size_t c = 0; c < 2; ++c)
        {
            const float peak = m.peak[c].exchange(0, std::memory_order_relaxed);
            const double db = juce::Decibels::gainToDecibels(static_cast<double>(peak), -60.0);
            level[c] = juce::jmax(db, level[c] - 30.0 * elapsed);
            now.bar[c] = juce::roundToInt(barLength * juce::jlimit(0.0, 1.0, (level[c] + 60) / 60));
        }
        if (now == shown)
            return;
        shown = now;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = ui.theme;
        const auto block = [&](int x, int width, const juce::String& title, const juce::String& value)
        {
            g.setFont(t.font(Weight::Regular, t.labelSize));
            g.setColour(t.textSecondary);
            g.drawText(title, x, 10, width, 16, juce::Justification::centred, false);
            g.setColour(t.text);
            g.drawText(value, x, 27, width, 16, juce::Justification::centred, false);
        };
        block(0, 46, "Voices", juce::String(shown.voices) + "/32");
        block(48, 38, "CPU", juce::String(shown.load) + " %");
        block(88, 28, "MIDI", {});
        ui.look->sourceDot(g, { 102, 35 }, 1.6f * t.dotSize, shown.midi ? t.accentHighlight : t.meterTrack);
        for (size_t c = 0; c < 2; ++c)
        {
            const float y = c == 0 ? 20.0f : 29.0f;
            g.setColour(t.meterTrack);
            g.fillRect(120.0f, y, static_cast<float>(barLength), 6.0f);
            g.setColour(t.accentHighlight);
            g.fillRect(120.0f, y, static_cast<float>(shown.bar[c]), 6.0f);
            g.setColour(shown.limited ? t.warning : t.meterTrack);
            g.fillRect(122.0f + static_cast<float>(barLength), y, 5.0f, 6.0f);
        }
    }

private:
    static constexpr int barLength = 34;
    struct Shown
    {
        int voices = 0, load = 0;
        bool midi = false, limited = false;
        std::array<int, 2> bar {};
        bool operator==(const Shown&) const = default;
    };
    Ui& ui;
    Shown shown;
    std::uint32_t midiCount = 0;
    double midiTime = 0, limitTime = 0;
    std::array<double, 2> level { -60, -60 };
};

// ================================================================================================
// Header
// ================================================================================================

Header::Header(Ui& u) : Group(u, false)
{
    /** The word mark is a button without a background. */
    class WordMark final : public Control
    {
    public:
        explicit WordMark(Ui& owner) : Control(owner) { setAccessibleName("About PolySub"); }
        void mouseUp(const juce::MouseEvent& e) override
        {
            if (getLocalBounds().contains(e.getPosition()))
                ui.showAboutDialog();
        }
        bool keyPressed(const juce::KeyPress& key) override
        {
            if (key != juce::KeyPress::returnKey && key != juce::KeyPress::spaceKey)
                return false;
            ui.showAboutDialog();
            return true;
        }

    protected:
        void draw(juce::Graphics& g) override
        {
            g.setColour(ui.theme.text);
            g.setFont(ui.theme.font(Weight::SemiBold, ui.theme.wordMarkSize));
            g.drawText("PolySub", area(), juce::Justification::centredLeft, false);
            if (showsFocus)
                look().focusRing(g, area());
        }
    };
    keep(std::make_unique<WordMark>(ui), { 16, 10, 82, 36 });

    constexpr const char* viewNames[] = { "Play", "Sound", "Matrix" };
    for (int i = 0; i < 3; ++i)
        views[static_cast<size_t>(i)] = &button(viewNames[i], { 104 + 54 * i, 13, 52, 30 }, [this, i] { ui.showView(static_cast<View>(i)); }, ActionButton::Kind::Synth);

    const auto iconButton = [this](const juce::String& title, juce::Path icon, juce::Rectangle<int> area, std::function<void()> action)
    {
        auto& b = button(title, area, std::move(action), ActionButton::Kind::Icon);
        b.setIcon(icon);
        b.setTooltip(title);
        return &b;
    };
    iconButton("Previous", linesOf({ { { 5, 0 }, { 0, 6 }, { 5, 12 } } }), { 274, 13, 26, 30 }, [this] { step(-1); });
    name = &button({}, { 300, 13, 140, 30 }, [this] { ui.searchPresets(); });
    iconButton("Next", linesOf({ { { 0, 0 }, { 5, 6 }, { 0, 12 } } }), { 440, 13, 26, 30 }, [this] { step(1); });
    button("Save", { 470, 13, 44, 30 }, [this] { ui.openSaveDialog(); });
    undo = iconButton("Undo", undoIcon(false), { 518, 13, 30, 30 }, [this] { ui.session.undo(); });
    redo = iconButton("Redo", undoIcon(true), { 548, 13, 30, 30 }, [this] { ui.session.redo(); });

    caption("Layer", { 584, 13, 30, 30 });
    layers[0] = &button("A", { 616, 13, 30, 30 }, [this] { ui.session.selectLayer(0); }, ActionButton::Kind::Synth);
    layers[1] = &button("B", { 648, 13, 48, 30 }, [this] { ui.session.selectLayer(1); }, ActionButton::Kind::Synth);
    multiSwitch(patch(pp::keyMode), "Key mode", { 704, 13, 158, 30 });
    const auto besideKnob = [this](int local, const juce::String& label, int x)
    { return &keep(std::make_unique<Knob>(ui, patch(local), label, 30.0f, KnobShape::Beside), { x, 11, 74, 34 }); };
    split = besideKnob(pp::split, "Split", 868);
    balance = besideKnob(pp::balance, "A/B", 938);
    besideKnob(pp::volume, "Volume", 1010);
    meters = new Meters(ui);
    keepOther(std::unique_ptr<juce::Component>(meters), { 1082, 0, 164, 56 });
    menu = iconButton("Menu", linesOf({ { { 0, 0 }, { 16, 0 } }, { { 0, 6 }, { 16, 6 } }, { { 0, 12 }, { 16, 12 } } }), { 1248, 13, 30, 30 }, [this] { showMainMenu(); });
}

void Header::paint(juce::Graphics& g) { g.fillAll(ui.theme.frame); }

juce::String Header::patchName() const
{
    const auto& s = ui.session;
    const int target = s.loadTarget();
    const auto shown = target == Session::wholePatch ? s.texts().name : juce::String(target == 0 ? "A: " : "B: ") + s.origin().name;
    return shown + (s.isModified() ? juce::String::fromUTF8(" \xe2\x80\xa2") : juce::String());
}

void Header::refresh()
{
    auto& s = ui.session;
    for (size_t i = 0; i < views.size(); ++i)
        views[i]->setLit(static_cast<int>(s.view()) == static_cast<int>(i));
    name->setText(patchName());
    undo->setFaded(!s.canUndo());
    redo->setFaded(!s.canRedo());
    const int keyMode = s.choice(patch(pp::keyMode));
    layers[1]->setText(keyMode == 0 ? "B off" : "B");
    for (int l = 0; l < 2; ++l)
        layers[static_cast<size_t>(l)]->setLit(s.layer() == l);
    split->setVisible(keyMode == 2);
    balance->setVisible(keyMode != 0);
    Group::refresh();
}

void Header::refreshMeters(double elapsed) { meters->update(elapsed); }

void Header::step(int direction)
{
    if (const auto* found = ui.session.neighbour(direction))
    {
        const auto entry = *found;
        ui.loadPreset(entry);
    }
}

void Header::showMainMenu()
{
    auto& s = ui.session;
    std::vector<MenuItem> items {
        { withDots("Settings"), ui.showSettingsDialog },
        { withDots("MIDI controllers"), ui.showMidiDialog },
        { withDots("Tuning"), ui.showTuningDialog },
        { "Init patch", [&s] { s.initPatch(); } },
        { "Copy layer A to B", [&s] { s.copyLayer(0); } },
        { "Copy layer B to A", [&s] { s.copyLayer(1); } },
        { "Swap layers", [&s] { s.swapLayers(); } },
        { withDots("Import preset"), [this] { chooseImport(); } },
        { withDots("Export preset"), [this] { exportPreset(); } },
        { "About", ui.showAboutDialog },
    };
    ui.showMenu(ui.canvas.getLocalArea(menu, menu->getLocalBounds()), std::move(items), "Menu");
}

void Header::chooseImport()
{
    chooser = std::make_unique<juce::FileChooser>("Import preset", juce::File(), "*.polysub");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& c)
                         {
                             if (const auto file = c.getResult(); file != juce::File())
                                 ui.importPreset(file);
                         });
}

void Header::exportPreset()
{
    const auto fileName = toJuce(presetFileName(ui.session.texts().name.toStdString()));
    chooser = std::make_unique<juce::FileChooser>("Export preset", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(fileName), "*.polysub");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                         [this](const juce::FileChooser& c)
                         {
                             auto file = c.getResult();
                             if (file == juce::File())
                                 return;
                             if (!file.hasFileExtension("polysub"))
                                 file = file.withFileExtension("polysub");
                             if (!ui.session.exportPreset(file))
                                 ui.showMessage("PolySub cannot write to " + file.getFullPathName() + ". The preset was not saved.");
                         });
}

// ================================================================================================
// StatusLine
// ================================================================================================

void StatusLine::refresh()
{
    auto& s = ui.session;
    juce::String newLeft, newRight;
    if (const auto* source = ui.addressed())
    {
        newLeft = source->statusText();
        newRight = source->hintText();
    }
    if (newLeft.isEmpty())
        newLeft = s.texts().name + ", " + s.texts().category;

    if (s.status().isNotEmpty())
        newRight = s.status();
    else if (s.isLearning())
        newRight = withDots("Move a controller");
    else if (ui.assignText.isNotEmpty())
        newRight = ui.assignText;
    else if (ui.assignSource() != 0)
        newRight = "Drag up or down on a ringed control to set the amount. Escape ends.";
    else if (newRight.isEmpty() && s.view() == View::Sound)
        newRight = "Drag to turn, Shift for fine, double-click to reset, right-click for MIDI CC";
    if (newLeft == left && newRight == right)
        return;
    left = newLeft;
    right = newRight;
    repaint();
}

void StatusLine::paint(juce::Graphics& g)
{
    const auto& t = ui.theme;
    g.fillAll(t.frame);
    auto area = getLocalBounds().reduced(16, 0);
    g.setFont(t.font(Weight::Regular, t.valueSize));
    g.setColour(t.text);
    g.drawText(left, area.removeFromLeft(560), juce::Justification::centredLeft, true);
    g.setColour(t.textSecondary);
    g.drawText(right, area, juce::Justification::centredRight, true);
}
