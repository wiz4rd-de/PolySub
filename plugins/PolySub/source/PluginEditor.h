#pragma once

// The editor (§5): header, one of three views and the status line on a canvas of 1280 x 800, which is
// scaled as a whole.

#include "PluginProcessor.h"
#include "ui/Header.h"
#include "ui/MatrixView.h"
#include "ui/PlayView.h"
#include "ui/SoundView.h"

class PolySubEditor final : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    static constexpr int width = 1280, height = 800;

    explicit PolySubEditor(PolySubAudioProcessor& processor);
    ~PolySubEditor() override;

    void resized() override {}
    void parentHierarchyChanged() override;
    void paint(juce::Graphics&) override {}
    bool keyPressed(const juce::KeyPress& key) override;
    void mouseDown(const juce::MouseEvent& e) override;
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    void showView(View view);
    void showParameter(int parameter);
    /** One tick of the timer; `elapsed` in seconds. */
    void update(double elapsed);

    // ---- Parts, for tests ----
    Ui& context() { return *ui; }
    juce::Component& content() { return canvas; }
    Header& header() { return *headerPart; }
    StatusLine& statusLine() { return *statusPart; }
    PlayView& playView() { return *play; }
    SoundView& soundView() { return *sound; }
    MatrixView& matrixView() { return *matrix; }
    std::uint32_t shownValues() const { return shownVersion; }

private:
    struct EditorLook;
    struct Canvas final : juce::Component
    {
        void paint(juce::Graphics& g) override { g.fillAll(Theme::standard().window); }
    };
    void timerCallback() override;
    void refresh();
    /** Brings the canvas and the window to the interface scale times the zoom of the desktop. */
    void fitScale();

    Session& session;
    std::unique_ptr<EditorLook> lookAndFeel;
    Canvas canvas;
    std::unique_ptr<Ui> ui;
    std::unique_ptr<Header> headerPart;
    std::unique_ptr<PlayView> play;
    std::unique_ptr<SoundView> sound;
    std::unique_ptr<MatrixView> matrix;
    std::unique_ptr<StatusLine> statusPart;
    std::unique_ptr<juce::TooltipWindow> tooltips;

    std::uint32_t shownVersion = 0, shownRevision = 0;
    double shownTempo = 0;
    double shownScale = 0;
    bool isFresh = false;
    double pulseTime = 0, meterTime = 0;
    double lastTick = 0;
    double lastRefresh = 0;
    bool skipsTick = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PolySubEditor)
};
