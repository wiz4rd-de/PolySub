#pragma once

// The drawings of §5 (R-U11) and those with handles (R-U10).

#include "Controls.h"
#include "Graphs.h"

/** Repaints when one of the numbers it depends on has changed. */
class Drawing : public juce::Component
{
public:
    explicit Drawing(Ui& u) : ui(u) {}
    void refresh();

protected:
    /** Everything the picture depends on. */
    virtual std::vector<double> inputs() const = 0;
    void addPositions(std::vector<double>& list, std::initializer_list<int> locals) const;

    Ui& ui;

private:
    std::vector<double> shown;
};

/** A drawing with handles. The pointer moves them, the parameters follow. */
class HandleDrawing : public Drawing, public StatusSource
{
public:
    explicit HandleDrawing(Ui& u);
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    juce::String hintText() const override;

    virtual int numHandles() const = 0;
    /** Centre inside this component. */
    virtual juce::Point<double> handlePosition(int h) const = 0;
    virtual juce::String handleText(int h, bool isDragged) const = 0;
    int draggedHandle() const { return dragged; }

protected:
    virtual void moveHandle(int h, juce::Point<double> to) = 0;
    virtual void pressed(int) {}
    virtual void released() {}
    /** The text next to the handle during a drag. */
    void drawTip(juce::Graphics& g) const;

private:
    int handleAt(juce::Point<float> p) const;
    void point(int h);
    int hovered = -1, dragged = -1;
    bool moved = false;
    juce::Point<double> offset, pressedAt;
};

class EnvelopeView final : public HandleDrawing
{
public:
    EnvelopeView(Ui& u, int envelope);
    void paint(juce::Graphics& g) override;
    int numHandles() const override { return graphs::EnvelopeShape::numHandles; }
    juce::Point<double> handlePosition(int h) const override { return shape().handle(h); }
    juce::String handleText(int h, bool isDragged) const override;
    graphs::EnvelopeShape shape() const;
    bool isHandleFilled(int h) const;
    /** Place of the dashed line, if it is shown. */
    std::optional<double> limitLine() const;
    juce::String limitText() const;

protected:
    std::vector<double> inputs() const override;
    void moveHandle(int h, juce::Point<double> to) override;
    void pressed(int h) override;
    void released() override;

private:
    int param(polysub::lp::EnvField f) const { return ui.at(polysub::lp::env(env, f)); }
    int style() const { return ui.session.choice(param(polysub::lp::EnvStyle)); }
    juce::String text(polysub::lp::EnvField f) const;
    int env;
    std::optional<double> frozen;
};

class FilterView final : public HandleDrawing
{
public:
    enum
    {
        Cutoff,
        HighPass
    };
    explicit FilterView(Ui& u) : HandleDrawing(u) { setTitle("Filter response"); }
    void paint(juce::Graphics& g) override;
    int numHandles() const override { return 2; }
    juce::Point<double> handlePosition(int h) const override;
    juce::String handleText(int h, bool isDragged) const override;
    juce::String note() const; ///< "Closest to High-pass 18 dB/oct", when the style lacks the chosen mode
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced(8, 0); }

protected:
    std::vector<double> inputs() const override;
    void moveHandle(int h, juce::Point<double> to) override;

private:
    double lowest() const { return getHeight() - 16; }
    static constexpr double highest = 20;
};

class OscillatorView final : public Drawing
{
public:
    OscillatorView(Ui& u, int oscillator) : Drawing(u), osc(oscillator) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics& g) override;

protected:
    std::vector<double> inputs() const override;

private:
    int osc;
};

class LfoView final : public Drawing
{
public:
    LfoView(Ui& u, int lfoNumber) : Drawing(u), lfo(lfoNumber) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics& g) override;

protected:
    std::vector<double> inputs() const override;

private:
    int lfo;
};

class CrossModView final : public Drawing
{
public:
    explicit CrossModView(Ui& u) : Drawing(u) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics& g) override;

protected:
    std::vector<double> inputs() const override;
};

class DelayView final : public Drawing
{
public:
    explicit DelayView(Ui& u) : Drawing(u) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics& g) override;

protected:
    std::vector<double> inputs() const override;
};

/** Tempo of R-A2: that of the host while there is one. */
double currentTempo(Ui& ui);

/** Three drawings with five points each; the points are controls. */
class TrackView final : public Drawing
{
public:
    TrackView(Ui& u, int track);
    void paint(juce::Graphics& g) override;
    void resized() override { place(); }
    void refreshAll();

    class Point;

protected:
    std::vector<double> inputs() const override;

private:
    void place();
    float xOf(int p) const;
    int track;
    std::array<std::unique_ptr<Point>, 5> points;
};

class TrackView::Point final : public ParamControl
{
public:
    Point(Ui& u, TrackView& v, int parameter, int number);
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

protected:
    void draw(juce::Graphics& g) override;
    void pressedAt(const juce::MouseEvent& e) override;

private:
    TrackView& view;
    float offset = 0;
    bool dragging = false;
};

/** The note-order drawing of the arpeggiator (§5.2). */
class ArpView final : public Drawing
{
public:
    explicit ArpView(Ui& u) : Drawing(u) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics& g) override;

    struct Bar
    {
        int key;
        bool isRepetition;
    };
    std::vector<Bar> bars() const;
    juce::String caption() const;

protected:
    std::vector<double> inputs() const override;

private:
    struct Pattern
    {
        std::vector<int> keys; ///< ascending, all octaves
        bool isExample = false;
        int mode = 0, cycle = 1;
    };
    Pattern pattern() const;
    int soundingStep() const;
};
