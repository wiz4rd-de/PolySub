#include "PluginEditor.h"

#include "DesktopScale.h"
#include "Session.h"
#include "ui/Overlays.h"

#include <cmath>

using namespace polysub;

/** Colours and fonts of the few JUCE widgets in use: text fields, lists, scroll bars, tooltips. */
struct PolySubEditor::EditorLook final : juce::LookAndFeel_V4
{
    EditorLook()
    {
        const auto& t = Theme::standard();
        setColour(juce::ScrollBar::thumbColourId, t.line);
        setColour(juce::ScrollBar::trackColourId, t.transparent);
        setColour(juce::TooltipWindow::backgroundColourId, t.raised);
        setColour(juce::TooltipWindow::textColourId, t.text);
    }
    int getDefaultScrollbarWidth() override { return 10; }

    static juce::TextLayout tipLayout(const juce::String& text)
    {
        const auto& t = Theme::standard();
        juce::AttributedString s;
        s.setJustification(juce::Justification::centredLeft);
        s.append(text, t.font(Weight::Regular, t.tipSize), t.text);
        juce::TextLayout layout;
        layout.createLayoutWithBalancedLineLengths(s, 400);
        return layout;
    }
    juce::Rectangle<int> getTooltipBounds(const juce::String& text, juce::Point<int> pointer, juce::Rectangle<int> parentArea) override
    {
        const auto layout = tipLayout(text);
        const int w = static_cast<int>(std::ceil(layout.getWidth())) + 16, h = static_cast<int>(std::ceil(layout.getHeight())) + 10;
        return juce::Rectangle<int>(pointer.x > parentArea.getCentreX() ? pointer.x - w - 12 : pointer.x + 16,
                                    pointer.y > parentArea.getCentreY() ? pointer.y - h - 6 : pointer.y + 14, w, h)
            .constrainedWithin(parentArea);
    }
    void drawTooltip(juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        const auto& t = Theme::standard();
        g.fillAll(t.raised);
        g.setColour(t.line);
        g.drawRect(0, 0, w, h);
        tipLayout(text).draw(g, juce::Rectangle<int>(w, h).reduced(8, 5).toFloat());
    }
};

PolySubEditor::PolySubEditor(PolySubAudioProcessor& p) : AudioProcessorEditor(p), session(p.session()), lookAndFeel(std::make_unique<EditorLook>())
{
    setLookAndFeel(lookAndFeel.get());
    setOpaque(true);
    setWantsKeyboardFocus(true);
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    canvas.setOpaque(true);
    canvas.setBounds(0, 0, width, height);
    addAndMakeVisible(canvas);
    canvas.addMouseListener(this, true);

    ui = std::make_unique<Ui>(p, canvas);
    ui->showView = [this](View v) { showView(v); };
    ui->showParameter = [this](int parameter) { showParameter(parameter); };
    ui->showSlot = [this](int slot) { matrix->focusSlot(slot); };
    ui->searchPresets = [this]
    {
        showView(View::Play);
        play->browser().focusSearch();
    };
    ui->showMidiDialog = [this] { ui->open(std::make_unique<MidiDialog>(*ui)); };
    ui->showSettingsDialog = [this] { ui->open(std::make_unique<SettingsDialog>(*ui)); };
    ui->showTuningDialog = [this] { ui->open(std::make_unique<TuningDialog>(*ui)); };
    ui->showAboutDialog = [this] { ui->open(std::make_unique<AboutDialog>(*ui)); };

    headerPart = std::make_unique<Header>(*ui);
    play = std::make_unique<PlayView>(*ui);
    sound = std::make_unique<SoundView>(*ui);
    matrix = std::make_unique<MatrixView>(*ui);
    statusPart = std::make_unique<StatusLine>(*ui);
    // Tab goes through the view first and then through the header (F-14).
    const auto place = [this](juce::Component& c, int y, int h, int focusOrder)
    {
        c.setBounds(0, y, width, h);
        c.setExplicitFocusOrder(focusOrder);
        canvas.addChildComponent(c);
    };
    place(*play, 56, 716, 1);
    place(*sound, 56, 716, 1);
    place(*matrix, 56, 716, 1);
    place(*headerPart, 0, 56, 2);
    place(*statusPart, 772, 28, 3);
    headerPart->setVisible(true);
    statusPart->setVisible(true);
    tooltips = std::make_unique<juce::TooltipWindow>(&canvas, 600);

    refresh();
    startTimer(17);
}

PolySubEditor::~PolySubEditor()
{
    stopTimer();
    session.cancelLearning();
    canvas.removeMouseListener(this);
    tooltips.reset();
    ui->closeAll();
    statusPart.reset();
    matrix.reset();
    sound.reset();
    play.reset();
    headerPart.reset();
    ui.reset();
    setLookAndFeel(nullptr);
}

void PolySubEditor::timerCallback()
{
    // Every second tick updates everything. The ticks between only look for a change after a quiet moment, so
    // that it shows within 50 ms (R-U5) and automation still draws no more than 30 times per second.
    skipsTick = !skipsTick;
    const bool hasChanged = shownVersion != session.values().version() || shownRevision != session.revision();
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (skipsTick)
    {
        if (hasChanged && now - lastRefresh > 30)
            refresh();
        return;
    }
    const double elapsed = lastTick > 0 ? juce::jlimit(0.0, 1.0, 0.001 * (now - lastTick)) : 0.033;
    lastTick = now;
    update(elapsed);
}

void PolySubEditor::parentHierarchyChanged()
{
    // Only the window tells what the host and JUCE already enlarge.
    if (getPeer() != nullptr)
        fitScale();
}

void PolySubEditor::fitScale()
{
    const double scale = session.settings().scale / 100.0 * desktop::missingZoom(getPeer());
    if (std::abs(scale - shownScale) < 0.001)
        return;
    shownScale = scale;
    canvas.setTransform(juce::AffineTransform::scale(static_cast<float>(scale)));
    setSize(juce::roundToInt(width * scale), juce::roundToInt(height * scale));
}

void PolySubEditor::update(double elapsed)
{
    fitScale(); // the desktop and the host can change their zoom at any time
    ui->sweep();
    const bool animated = session.settings().animations;
    pulseTime = session.isLearning() ? pulseTime + elapsed : 0;
    const float pulse = !session.isLearning() ? 0.0f : (animated ? 0.6f - 0.4f * static_cast<float>(std::cos(juce::MathConstants<double>::twoPi * pulseTime / 1.6)) : 1.0f);
    const double tempo = currentTempo(*ui);
    if (!isFresh || shownVersion != session.values().version() || shownRevision != session.revision() || !juce::exactlyEqual(pulse, ui->pulse)
        || !juce::exactlyEqual(tempo, shownTempo))
    {
        ui->pulse = pulse;
        shownTempo = tempo;
        refresh();
    }
    meterTime += elapsed;
    if (animated || meterTime >= 0.1)
    {
        headerPart->refreshMeters(meterTime);
        if (play->isVisible())
            play->refreshLive();
        meterTime = 0;
        if (auto* midi = dynamic_cast<MidiDialog*>(ui->top()))
            midi->refresh();
    }
    statusPart->refresh();
}

void PolySubEditor::refresh()
{
    isFresh = true;
    lastRefresh = juce::Time::getMillisecondCounterHiRes();
    shownVersion = session.values().version();
    shownRevision = session.revision();
    fitScale();
    const auto view = session.view();
    play->setVisible(view == View::Play);
    sound->setVisible(view == View::Sound);
    matrix->setVisible(view == View::Matrix);
    headerPart->refresh();
    if (view == View::Play)
        play->refresh();
    else if (view == View::Sound)
        sound->refresh();
    else
        matrix->refresh();
    if (auto* top = ui->top())
        top->refresh();
    statusPart->refresh();
}

void PolySubEditor::showView(View view)
{
    if (view != View::Sound)
        ui->setAssignSource(SrcNone);
    session.selectView(view);
    refresh();
}

void PolySubEditor::showParameter(int parameter)
{
    showView(View::Sound);
    if (auto* control = sound->reveal(localOf(parameter)))
    {
        ui->usesKeyboard = true; // shows where the control is
        control->grabKeyboardFocus();
    }
}

void PolySubEditor::mouseDown(const juce::MouseEvent&) { ui->usesKeyboard = false; }

bool PolySubEditor::keyPressed(const juce::KeyPress& key)
{
    if (ui->top() != nullptr)
        return false;
    const auto mods = key.getModifiers();
    const int code = juce::CharacterFunctions::toUpperCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
    if (key.getKeyCode() == juce::KeyPress::escapeKey)
    {
        if (ui->assignSource() == SrcNone && !session.isLearning())
            return false;
        ui->setAssignSource(SrcNone);
        session.cancelLearning();
        refresh();
        return true;
    }
    if (!mods.isCommandDown() || mods.isAltDown())
        return false;
    if (code >= '1' && code <= '3')
        showView(static_cast<View>(code - '1'));
    else if (code == 'L')
        session.selectLayer(1 - session.layer());
    else if (code == 'S')
        ui->openSaveDialog();
    else if (code == 'Z')
    {
        if (mods.isShiftDown())
            session.redo();
        else
            session.undo();
    }
    else
        return false;
    refresh();
    return true;
}

bool PolySubEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    return std::any_of(files.begin(), files.end(), [](const juce::String& f) { return f.endsWithIgnoreCase(".polysub"); });
}

void PolySubEditor::filesDropped(const juce::StringArray& files, int, int)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase(".polysub"))
        {
            ui->importPreset(juce::File(f));
            return;
        }
}
