#include "Drawings.h"

#include "Arpeggiator.h"
#include "Styles.h"

#include <cmath>

using namespace polysub;

namespace
{
juce::String join(const juce::String& a, const juce::String& b) { return a + " " + toJuce(middleDot) + " " + b; }

void strokeAt(juce::Graphics& g, juce::Path path, juce::Point<float> origin, juce::Colour colour, float width)
{
    path.applyTransform(juce::AffineTransform::translation(origin));
    g.setColour(colour);
    g.strokePath(path, juce::PathStrokeType(width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
} // namespace

double currentTempo(Ui& ui)
{
    const auto& m = ui.processor.monitor;
    return m.hasHostTempo.load(std::memory_order_relaxed) ? m.tempo.load(std::memory_order_relaxed) : ui.session.value(patchParam(pp::tempo));
}

// ================================================================================================
// Drawing, HandleDrawing
// ================================================================================================

void Drawing::refresh()
{
    auto now = inputs();
    if (now == shown)
        return;
    shown = std::move(now);
    repaint();
}

void Drawing::addPositions(std::vector<double>& list, std::initializer_list<int> locals) const
{
    for (const int local : locals)
        list.push_back(ui.session.position(ui.at(local)));
}

HandleDrawing::HandleDrawing(Ui& u) : Drawing(u) { setWantsKeyboardFocus(false); }

int HandleDrawing::handleAt(juce::Point<float> p) const
{
    constexpr double reach = 12;
    int best = -1;
    double bestDistance = 1000;
    for (int h = 0; h < numHandles(); ++h)
    {
        const auto d = handlePosition(h) - p.toDouble();
        if (std::abs(d.x) <= reach && std::abs(d.y) <= reach && d.getDistanceFromOrigin() < bestDistance)
        {
            best = h;
            bestDistance = d.getDistanceFromOrigin();
        }
    }
    return best;
}

void HandleDrawing::point(int h)
{
    if (h == hovered)
        return;
    hovered = h;
    ui.pointed = h >= 0 ? this : nullptr;
    setMouseCursor(h >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
    repaint();
}

void HandleDrawing::mouseMove(const juce::MouseEvent& e) { point(handleAt(e.position)); }

void HandleDrawing::mouseExit(const juce::MouseEvent&)
{
    if (dragged < 0)
        point(-1);
}

void HandleDrawing::mouseDown(const juce::MouseEvent& e)
{
    if (ui.session.isLearning())
    {
        ui.session.cancelLearning();
        return;
    }
    if (e.mods.isPopupMenu())
        return;
    dragged = handleAt(e.position);
    if (dragged < 0)
        return;
    moved = false;
    pressedAt = e.position.toDouble();
    offset = handlePosition(dragged) - pressedAt;
    point(dragged);
    pressed(dragged);
    repaint();
}

void HandleDrawing::mouseDrag(const juce::MouseEvent& e)
{
    if (dragged < 0)
        return;
    const auto p = e.position.toDouble();
    if (!moved)
    {
        if (p == pressedAt)
            return;
        moved = true;
        ui.session.beginGesture();
    }
    moveHandle(dragged, p + offset);
    repaint();
}

void HandleDrawing::mouseUp(const juce::MouseEvent& e)
{
    if (dragged < 0)
        return;
    if (moved)
        ui.session.endGesture();
    dragged = -1;
    released();
    point(handleAt(e.position));
    repaint();
}

juce::String HandleDrawing::hintText() const
{
    if (dragged >= 0)
        return handleText(dragged, true);
    return hovered >= 0 && hovered < numHandles() ? handleText(hovered, false) : juce::String();
}

void HandleDrawing::drawTip(juce::Graphics& g) const
{
    if (dragged < 0)
        return;
    const auto& t = ui.theme;
    const auto text = handleText(dragged, true);
    const auto font = t.font(Weight::Medium, t.tipSize);
    const float width = juce::jmin(static_cast<float>(getWidth()), juce::GlyphArrangement::getStringWidth(font, text) + 12), height = 20;
    const auto h = handlePosition(dragged).toFloat();
    const float y = h.y < 1.7f * height ? h.y + t.handleRadiusDragged + 4 : h.y - t.handleRadiusDragged - 4 - height;
    const juce::Rectangle<float> box(juce::jlimit(0.0f, static_cast<float>(getWidth()) - width, h.x - 0.5f * width),
                                     juce::jlimit(0.0f, static_cast<float>(getHeight()) - height, y), width, height);
    g.setColour(t.raised);
    g.fillRoundedRectangle(box, t.keyRadius);
    g.setColour(t.text);
    g.setFont(font);
    g.drawText(text, box, juce::Justification::centred, true);
}

// ================================================================================================
// EnvelopeView
// ================================================================================================

EnvelopeView::EnvelopeView(Ui& u, int envelope) : HandleDrawing(u), env(envelope)
{
    setTitle("Envelope " + juce::String(envelope + 1) + " shape");
}

std::vector<double> EnvelopeView::inputs() const
{
    std::vector<double> list { static_cast<double>(ui.layer()) };
    addPositions(list, { lp::env(env, lp::EnvStyle), lp::env(env, lp::EnvDelay), lp::env(env, lp::EnvAttack), lp::env(env, lp::EnvDecay),
                         lp::env(env, lp::EnvSustain), lp::env(env, lp::EnvRelease), lp::env(env, lp::EnvAmp), lp::env(env, lp::EnvInit),
                         lp::env(env, lp::EnvMode) });
    return list;
}

graphs::EnvelopeShape EnvelopeView::shape() const
{
    return { ui.session.values(), ui.layer(), env, style(), static_cast<double>(getWidth()), static_cast<double>(getHeight()), frozen };
}

bool EnvelopeView::isHandleFilled(int h) const
{
    const auto s = static_cast<Style>(style());
    return h != graphs::EnvelopeShape::Start || s == Style::M12 || s == Style::CS;
}

juce::String EnvelopeView::text(lp::EnvField f) const
{
    return toJuce(valueText(param(f), ui.session.position(param(f)), ui.session.values()));
}

juce::String EnvelopeView::handleText(int h, bool) const
{
    using Shape = graphs::EnvelopeShape;
    switch (h)
    {
        case Shape::Start:
        {
            const auto t = join("Delay " + text(lp::EnvDelay), "Start " + text(lp::EnvInit));
            return isHandleFilled(h) ? t : t + " (added by PolySub, not on the original " + styleTexts(style()).label + ")";
        }
        case Shape::Peak: return join("Attack " + text(lp::EnvAttack), "Peak " + text(lp::EnvAmp));
        case Shape::Corner: return join("Decay " + text(lp::EnvDecay), "Sustain " + text(lp::EnvSustain));
        default: return "Release " + text(lp::EnvRelease);
    }
}

void EnvelopeView::pressed(int) { frozen = shape().c; }

void EnvelopeView::released() { frozen.reset(); }

void EnvelopeView::moveHandle(int h, juce::Point<double> to)
{
    using Shape = graphs::EnvelopeShape;
    const auto s = shape();
    const double seconds = s.secondsFor(to.x - s.segmentStart(h)), output = s.axis.output(to.y);
    const auto set = [this](lp::EnvField f, double x) { ui.session.change(param(f), juce::jlimit(0.0, 1.0, x)); };
    switch (h)
    {
        case Shape::Start:
            set(lp::EnvDelay, paramInfo(param(lp::EnvDelay)).positionOf(seconds));
            set(lp::EnvInit, -output / juce::jmax(s.amp, 0.05));
            break;
        case Shape::Peak:
            set(lp::EnvAttack, envAttackPosition(style(), seconds));
            set(lp::EnvAmp, output);
            break;
        case Shape::Corner:
            set(lp::EnvDecay, envDecayPosition(style(), seconds));
            set(lp::EnvSustain, (output / juce::jmax(s.amp, 0.02) + s.init) / (1 + s.init));
            break;
        default: set(lp::EnvRelease, envDecayPosition(style(), seconds)); break;
    }
}

std::optional<double> EnvelopeView::limitLine() const
{
    if (draggedHandle() < 0)
        return {};
    const double x = shape().limit(draggedHandle());
    return x < getWidth() ? std::optional(x) : std::nullopt;
}

juce::String EnvelopeView::limitText() const { return juce::String(styleTexts(style()).label) + " limit"; }

void EnvelopeView::paint(juce::Graphics& g)
{
    const auto& t = ui.theme;
    const auto s = shape();
    const auto colour = t.source[static_cast<size_t>(SrcEnv1 + env)];
    const float width = static_cast<float>(getWidth()), base = static_cast<float>(s.axis.base);
    ui.look->inset(g, getLocalBounds().toFloat());
    g.setColour(t.line);
    g.drawLine(0, base, width, base, t.hairline);

    const auto line = s.line();
    auto fill = line;
    fill.lineTo(static_cast<float>(s.x[5]), base);
    fill.lineTo(static_cast<float>(s.x[0]), base);
    fill.closeSubPath();
    g.setColour(colour.withMultipliedAlpha(t.graphFill));
    g.fillPath(fill);
    strokeAt(g, line, {}, colour, t.graphLine);

    g.setColour(t.textSecondary);
    g.setFont(t.font(Weight::Regular, t.labelSize));
    constexpr const char* letters[] = { "Dl", "A", "D", "S", "R" };
    for (size_t i = 0; i < 5; ++i)
        if (const auto left = static_cast<float>(s.x[i]), right = static_cast<float>(s.x[i + 1]); right - left > (i == 0 ? 14.0f : 9.0f))
            g.drawText(letters[i], juce::Rectangle<float>(left - 6, static_cast<float>(getHeight()) - 15, right - left + 12, 14), juce::Justification::centred, false);

    if (const auto x = limitLine())
    {
        const auto at = static_cast<float>(*x);
        g.setColour(t.textSecondary);
        g.drawDashedLine({ at, 0, at, static_cast<float>(getHeight()) }, t.dash, 2, t.hairline);
        g.drawText(limitText(), juce::Rectangle<float>(at - 74, static_cast<float>(getHeight()) - 30, 70, 14), juce::Justification::centredRight, false);
    }
    for (int h = numHandles(); --h >= 0;)
        ui.look->handle(g, s.handle(h).toFloat(), colour, isHandleFilled(h), h == draggedHandle());
    drawTip(g);
}

// ================================================================================================
// FilterView
// ================================================================================================

std::vector<double> FilterView::inputs() const
{
    std::vector<double> list { static_cast<double>(ui.layer()) };
    addPositions(list, { lp::fltStyle, lp::fltMode, lp::fltCutoff, lp::fltReso, lp::hpfMode, lp::hpfCutoff, lp::hpfReso, lp::hpfJ6Step });
    return list;
}

juce::Point<double> FilterView::handlePosition(int h) const
{
    const auto area = plot().toDouble();
    const auto height = [&](double resonance) { return lowest() - resonance * (lowest() - highest); };
    auto& s = ui.session;
    if (h == Cutoff)
        return { area.getX() + area.getWidth() * s.position(ui.at(lp::fltCutoff)), height(s.position(ui.at(lp::fltReso))) };
    const double place = juce::jlimit(0.0, 1.0, graphs::frequencyPlace(s.value(ui.at(lp::hpfCutoff))));
    return { area.getX() + area.getWidth() * place, s.choice(ui.at(lp::hpfMode)) == 1 ? height(s.position(ui.at(lp::hpfReso))) : lowest() };
}

void FilterView::moveHandle(int h, juce::Point<double> to)
{
    const auto area = plot().toDouble();
    const double across = juce::jlimit(0.0, 1.0, (to.x - area.getX()) / area.getWidth());
    const double up = juce::jlimit(0.0, 1.0, (lowest() - to.y) / (lowest() - highest));
    auto& s = ui.session;
    if (h == Cutoff)
    {
        s.change(ui.at(lp::fltCutoff), across);
        s.change(ui.at(lp::fltReso), up);
        return;
    }
    const auto& info = paramInfo(ui.at(lp::hpfCutoff));
    s.change(ui.at(lp::hpfCutoff), across > 0 ? info.positionOf(graphs::lowestHz * std::pow(graphs::highestHz / graphs::lowestHz, across)) : 0.0);
    if (s.choice(ui.at(lp::hpfMode)) == 1)
        s.change(ui.at(lp::hpfReso), up);
}

juce::String FilterView::handleText(int h, bool isDragged) const
{
    auto& s = ui.session;
    const auto text = [&](int local) { return toJuce(valueText(ui.at(local), s.position(ui.at(local)), s.values())); };
    if (h == Cutoff)
        return join("Cutoff " + text(lp::fltCutoff), "Resonance " + text(lp::fltReso)) + (isDragged ? "" : ". Drag sideways for cutoff, up for resonance.");
    auto words = "High-pass " + text(lp::hpfCutoff);
    if (s.choice(ui.at(lp::hpfMode)) == 1)
        words = join(words, "Resonance " + text(lp::hpfReso));
    return words + (isDragged ? "" : ". Drag sideways.");
}

juce::String FilterView::note() const
{
    const int mode = ui.session.choice(ui.at(lp::fltMode));
    const bool isReplaced = resolveFilter(ui.session.choice(ui.at(lp::fltStyle)), mode).fallback;
    return isReplaced ? "Closest to " + toJuce(filterModeNames()[static_cast<size_t>(mode)]) : juce::String();
}

void FilterView::paint(juce::Graphics& g)
{
    const auto& t = ui.theme;
    const auto area = plot();
    const float height = static_cast<float>(getHeight());
    ui.look->inset(g, getLocalBounds().toFloat());
    g.setFont(t.font(Weight::Regular, t.labelSize));
    constexpr std::pair<double, const char*> grid[] = { { 100, "100" }, { 1000, "1k" }, { 10000, "10k" } };
    for (const auto& [hz, name] : grid)
    {
        const float x = area.getX() + area.getWidth() * static_cast<float>(graphs::frequencyPlace(hz));
        g.setColour(t.line.withMultipliedAlpha(0.7f));
        g.drawLine(x, 0, x, height, t.hairline);
        g.setColour(t.textSecondary);
        g.drawText(name, juce::Rectangle<float>(x + 3, height - 15, 40, 14), juce::Justification::centredLeft, false);
    }
    const float zero = height * static_cast<float>(graphs::highestDb / (graphs::highestDb - graphs::lowestDb));
    g.setColour(t.line);
    g.drawLine(area.getX(), zero, area.getRight(), zero, t.hairline);
    g.setColour(t.textSecondary);
    g.drawText("0 dB", juce::Rectangle<float>(area.getX(), zero - 15, 40, 14), juce::Justification::centredLeft, false);

    auto line = graphs::response(ui.session.values(), ui.layer(), ui.session.choice(ui.at(lp::fltStyle)), area.getWidth(), height);
    line.applyTransform(juce::AffineTransform::translation(area.getPosition()));
    auto fill = line;
    fill.lineTo(area.getBottomRight());
    fill.lineTo(area.getBottomLeft());
    fill.closeSubPath();
    g.setColour(t.accentHighlight.withMultipliedAlpha(t.graphFill));
    g.fillPath(fill);
    strokeAt(g, line, {}, t.accentHighlight, t.graphLine);
    g.setColour(t.text);
    g.drawText(note(), area.withHeight(18), juce::Justification::centredRight, false);
    for (int h = numHandles(); --h >= 0;)
        ui.look->handle(g, handlePosition(h).toFloat(), h == Cutoff ? t.accentHighlight : t.textSecondary, true, h == draggedHandle());
    drawTip(g);
}

// ================================================================================================
// Waves
// ================================================================================================

std::vector<double> OscillatorView::inputs() const
{
    std::vector<double> list { static_cast<double>(ui.layer()) };
    for (const auto f : { lp::OscStyle, lp::OscSaw, lp::OscPulse, lp::OscTri, lp::OscSine, lp::OscPw, lp::OscLevel })
        list.push_back(ui.session.position(ui.at(lp::osc(osc, f))));
    return list;
}

void OscillatorView::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    ui.look->inset(g, area);
    const bool isSilent = ui.session.position(ui.at(lp::osc(osc, lp::OscLevel))) <= 0;
    const auto inner = area.reduced(8, 6);
    strokeAt(g, graphs::oscillatorWave(ui.session.values(), ui.layer(), osc, inner.getWidth(), inner.getHeight()), inner.getPosition(),
             isSilent ? ui.theme.textSecondary : ui.theme.accentHighlight, ui.theme.iconLine);
}

std::vector<double> LfoView::inputs() const
{
    std::vector<double> list { static_cast<double>(ui.layer()) };
    addPositions(list, { lp::lfo(lfo, lp::LfoStyle), lp::lfo(lfo, lp::LfoWave), lp::lfo(lfo, lp::LfoAmp), lp::lfo(lfo, lp::LfoPhase) });
    return list;
}

void LfoView::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    ui.look->inset(g, area);
    const auto inner = area.reduced(6);
    auto& s = ui.session;
    const int style = s.choice(ui.at(lp::lfo(lfo, lp::LfoStyle))), wave = s.choice(ui.at(lp::lfo(lfo, lp::LfoWave)));
    const float zero = inner.getY() + graphs::lfoZeroLine(style, wave, inner.getHeight());
    g.setColour(ui.theme.line);
    g.drawLine(0, zero, area.getWidth(), zero, ui.theme.hairline);
    strokeAt(g,
             graphs::lfoWave(style, wave, 2, s.value(ui.at(lp::lfo(lfo, lp::LfoAmp))),
                             s.position(ui.at(lp::lfo(lfo, lp::LfoPhase))), inner.getWidth(), inner.getHeight()),
             inner.getPosition(), ui.theme.source[static_cast<size_t>(SrcLfo1 + lfo)], ui.theme.graphLine);
}

std::vector<double> CrossModView::inputs() const
{
    std::vector<double> list { static_cast<double>(ui.layer()) };
    addPositions(list, { lp::osc(0, lp::OscStyle), lp::osc(0, lp::OscSaw), lp::osc(0, lp::OscPulse), lp::osc(0, lp::OscTri), lp::osc(0, lp::OscSine),
                         lp::osc(0, lp::OscPw), lp::xmodOscAmt, lp::xmodInvert, lp::xmodToOsc1, lp::xmodToPw1 });
    return list;
}

void CrossModView::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    ui.look->inset(g, area);
    const auto inner = area.reduced(8, 6);
    strokeAt(g, graphs::crossModulatedWave(ui.session.values(), ui.layer(), inner.getWidth(), inner.getHeight()), inner.getPosition(),
             ui.theme.accentHighlight, ui.theme.iconLine);
}

// ================================================================================================
// DelayView
// ================================================================================================

std::vector<double> DelayView::inputs() const
{
    std::vector<double> list { static_cast<double>(ui.layer()), currentTempo(ui) };
    addPositions(list, { lp::dlySync, lp::dlyTime, lp::dlyNote, lp::dlyFeel, lp::dlyFeedback, lp::dlyDecay, lp::dlyMix });
    return list;
}

void DelayView::paint(juce::Graphics& g)
{
    const auto& t = ui.theme;
    ui.look->inset(g, getLocalBounds().toFloat());
    const auto area = getLocalBounds().toFloat().reduced(8, 8);
    constexpr float barWidth = 5;
    for (const auto& r : graphs::repeats(ui.session.values(), ui.layer(), currentTempo(ui)))
    {
        const float x = area.getX() + (area.getWidth() - barWidth) * static_cast<float>(r.seconds / graphs::repeatsShown);
        const float height = juce::jmax(2.0f, area.getHeight() * static_cast<float>(r.level));
        g.setColour(r.seconds > 0 ? t.accent.interpolatedWith(t.accentHighlight, static_cast<float>(r.brightness)) : t.text);
        g.fillRect(x, area.getBottom() - height, barWidth, height);
    }
}

// ================================================================================================
// TrackView
// ================================================================================================

TrackView::Point::Point(Ui& u, TrackView& v, int parameter, int number) : ParamControl(u, parameter, juce::String(number)), view(v)
{
    setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void TrackView::Point::draw(juce::Graphics& g)
{
    look().handle(g, area().getCentre(), ui.theme.accentHighlight, true, dragging);
    if (learning > 0 || showsFocus)
    {
        g.setColour(showsFocus ? ui.theme.focus : ui.theme.accentHover.withMultipliedAlpha(learning));
        g.drawEllipse(area().reduced(2), 2 * ui.theme.hairline);
    }
}

void TrackView::Point::pressedAt(const juce::MouseEvent& e) { offset = area().getCentreY() - e.position.y; }

void TrackView::Point::mouseDrag(const juce::MouseEvent& e)
{
    if (ignorePress)
        return;
    const float y = e.getEventRelativeTo(&view).position.y + offset;
    const auto travel = static_cast<float>(view.getHeight() - getHeight());
    const double x = juce::jlimit(0.0, 1.0, 1.0 - static_cast<double>((y - 0.5f * static_cast<float>(getHeight())) / travel));
    if (!dragging)
    {
        if (std::abs(x - position()) < 1.0 / static_cast<double>(4 * travel))
            return;
        dragging = true;
        ui.session.beginGesture();
    }
    setPosition(x);
    view.refreshAll();
}

void TrackView::Point::mouseUp(const juce::MouseEvent&)
{
    if (dragging)
        ui.session.endGesture();
    dragging = false;
    repaint();
}

void TrackView::Point::mouseDoubleClick(const juce::MouseEvent&)
{
    if (!ignorePress)
        setToDefault();
}

TrackView::TrackView(Ui& u, int trackNumber) : Drawing(u), track(trackNumber)
{
    setInterceptsMouseClicks(false, true);
    for (int p = 0; p < 5; ++p)
    {
        points[static_cast<size_t>(p)] = std::make_unique<Point>(ui, *this, lp::trkPoint(track, p), p + 1);
        addAndMakeVisible(*points[static_cast<size_t>(p)]);
    }
}

std::vector<double> TrackView::inputs() const
{
    std::vector<double> list { static_cast<double>(ui.layer()) };
    for (int p = 0; p < 5; ++p)
        list.push_back(ui.session.position(ui.at(lp::trkPoint(track, p))));
    return list;
}

float TrackView::xOf(int p) const { return 14 + static_cast<float>(p) * static_cast<float>(getWidth() - 28) / 4; }

void TrackView::place()
{
    constexpr int size = 24;
    for (int p = 0; p < 5; ++p)
    {
        const double x = ui.session.position(ui.at(lp::trkPoint(track, p)));
        const auto centre = juce::Point<double>(static_cast<double>(xOf(p)), 0.5 * size + (1 - x) * (getHeight() - size)).roundToInt();
        points[static_cast<size_t>(p)]->setBounds(juce::Rectangle<int>(size, size).withCentre(centre));
    }
}

void TrackView::refreshAll()
{
    place();
    refresh();
    for (auto& p : points)
        p->refresh();
}

void TrackView::paint(juce::Graphics& g)
{
    const auto& t = ui.theme;
    ui.look->inset(g, getLocalBounds().toFloat());
    g.setColour(t.line);
    g.drawHorizontalLine(getHeight() / 2, 0, static_cast<float>(getWidth()));
    juce::Path line;
    g.setFont(t.font(Weight::Regular, t.labelSize));
    for (int p = 0; p < 5; ++p)
    {
        const auto c = points[static_cast<size_t>(p)]->getBounds().getCentre().toFloat();
        if (p == 0)
            line.startNewSubPath(c);
        else
            line.lineTo(c);
        // The label of the point: its number, below or above it.
        const float y = c.y > 0.5f * static_cast<float>(getHeight()) ? c.y - 24 : c.y + 10;
        g.setColour(t.textSecondary);
        g.drawText(points[static_cast<size_t>(p)]->label(), juce::Rectangle<float>(c.x - 10, y, 20, 14), juce::Justification::centred, false);
    }
    strokeAt(g, line, {}, t.accentHighlight, t.iconLine);
}

// ================================================================================================
// ArpView
// ================================================================================================

ArpView::Pattern ArpView::pattern() const
{
    Pattern p;
    std::vector<int> notes;
    const auto& m = ui.processor.monitor;
    for (size_t half = 0; half < 2; ++half)
    {
        const auto bits = m.arpKeys[half].load(std::memory_order_relaxed);
        for (int k = 0; k < 64; ++k)
            if ((bits >> k & 1u) != 0)
                notes.push_back(static_cast<int>(half) * 64 + k);
    }
    p.isExample = notes.size() < 2;
    if (p.isExample)
        notes = { 60, 64, 67 };
    const auto at = [this](int local) { return ui.session.value(patchParam(local)); };
    const int range = static_cast<int>(at(pp::arpRange));
    p.mode = ui.session.choice(patchParam(pp::arpMode));
    for (int octave = 0; octave < range; ++octave)
        for (const int k : notes)
            p.keys.push_back(k + 12 * octave);
    p.cycle = Arpeggiator::cycleLength(p.mode, static_cast<int>(p.keys.size()));
    return p;
}

std::vector<ArpView::Bar> ArpView::bars() const
{
    const auto p = pattern();
    const int n = static_cast<int>(p.keys.size()), count = juce::jlimit(8, 48, 2 * p.cycle);
    std::vector<Bar> list;
    for (int i = 0; i < count; ++i)
    {
        const int place = p.mode == Arpeggiator::RandomNote ? (7 * i + 3 + i % 3) % n : Arpeggiator::placeOfStep(p.mode, n, i % p.cycle);
        list.push_back({ p.keys[static_cast<size_t>(place)], i >= p.cycle });
    }
    return list;
}

juce::String ArpView::caption() const
{
    const auto p = pattern();
    const juce::String start = p.isExample ? "Example C E G, " : "Your keys, ";
    return p.mode == Arpeggiator::RandomNote ? start + "random order" : start + juce::String(p.cycle) + " steps, then repeats";
}

int ArpView::soundingStep() const
{
    const auto& m = ui.processor.monitor;
    const bool isShown = m.arpNote.load(std::memory_order_relaxed) >= 0 && ui.session.choice(patchParam(pp::arpMode)) != Arpeggiator::RandomNote
                         && !pattern().isExample;
    return isShown ? m.arpStep.load(std::memory_order_relaxed) : -1;
}

std::vector<double> ArpView::inputs() const
{
    std::vector<double> list { static_cast<double>(soundingStep()), ui.session.position(patchParam(pp::arpMode)), ui.session.position(patchParam(pp::arpRange)),
                               ui.session.position(patchParam(pp::arpGate)) };
    for (const auto& half : ui.processor.monitor.arpKeys)
    {
        const auto bits = half.load(std::memory_order_relaxed);
        list.push_back(static_cast<double>(bits & 0xffffffffu));
        list.push_back(static_cast<double>(bits >> 32));
    }
    return list;
}

void ArpView::paint(juce::Graphics& g)
{
    const auto& t = ui.theme;
    ui.look->inset(g, getLocalBounds().toFloat());
    const auto area = getLocalBounds().toFloat().reduced(10);
    const auto list = bars();
    const auto [low, high] = std::minmax_element(list.begin(), list.end(), [](const Bar& a, const Bar& b) { return a.key < b.key; });
    const float step = area.getWidth() / static_cast<float>(list.size()), gate = static_cast<float>(0.01 * ui.session.value(patchParam(pp::arpGate)));
    const float span = static_cast<float>(juce::jmax(1, high->key - low->key));
    const float barHeight = juce::jlimit(3.0f, 10.0f, area.getHeight() / (span + 1));
    const int sounding = soundingStep();
    for (size_t i = 0; i < list.size(); ++i)
    {
        const float y = area.getBottom() - barHeight - (area.getHeight() - barHeight) * static_cast<float>(list[i].key - low->key) / span;
        g.setColour(static_cast<int>(i) == sounding ? t.text : (list[i].isRepetition ? t.accentDark : t.accentHighlight));
        g.fillRoundedRectangle(area.getX() + step * static_cast<float>(i), y, juce::jmax(2.0f, step * gate - 1), barHeight, t.hairline);
    }
}
