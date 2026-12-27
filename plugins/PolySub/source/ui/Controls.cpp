#include "Controls.h"

#include "Format.h"
#include "Overlays.h"
#include "Styles.h"

#include <algorithm>
#include <cmath>
#include <numeric>

using namespace polysub;

// ================================================================================================
// Control
// ================================================================================================

Control::Control(Ui& u) : ui(u) { setWantsKeyboardFocus(true); }

void Control::paint(juce::Graphics& g)
{
    if (dimmed)
        g.beginTransparencyLayer(ui.theme.dimmed);
    draw(g);
    if (dimmed)
        g.endTransparencyLayer();
}

void Control::mouseEnter(const juce::MouseEvent&)
{
    ui.pointed = this;
    repaint();
}

void Control::mouseExit(const juce::MouseEvent&)
{
    if (ui.pointed == this)
        ui.pointed = nullptr;
    repaint();
}

void Control::focusGained(FocusChangeType cause)
{
    if (cause == focusChangedByTabKey)
        ui.usesKeyboard = true;
    showsFocus = ui.usesKeyboard && cause != focusChangedByMouseClick;
    repaint();
}

void Control::focusLost(FocusChangeType)
{
    showsFocus = false;
    repaint();
}

void Control::setDimmed(bool isNowDimmed)
{
    if (dimmed == isNowDimmed)
        return;
    dimmed = isNowDimmed;
    repaint();
}

ControlState Control::state(bool isOn) const
{
    return { isOn, isMouseOver(), pressed, showsFocus, learning };
}

// ================================================================================================
// ActionButton
// ================================================================================================

ActionButton::ActionButton(Ui& u, const juce::String& t, std::function<void()> action, Kind k)
    : Control(u), onClick(std::move(action)), label(t), kind(k)
{
    setAccessibleName(t);
}

void ActionButton::setText(const juce::String& t)
{
    if (label == t)
        return;
    label = t;
    setAccessibleName(t);
    repaint();
}

void ActionButton::setLit(bool isNowLit)
{
    if (lit == isNowLit)
        return;
    lit = isNowLit;
    repaint();
}

void ActionButton::draw(juce::Graphics& g)
{
    const auto s = state(lit);
    switch (kind)
    {
        case Kind::Plain: look().plainButton(g, area(), label, s); break;
        case Kind::Synth: look().synthButton(g, area(), label, s); break;
        case Kind::Icon: look().iconButton(g, area(), icon, false, s); break;
        case Kind::IconOnRaised: look().iconButton(g, area(), icon, true, s); break;
        case Kind::Character: look().characterButton(g, area(), label, s); break;
    }
}

void ActionButton::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onContextMenu)
            onContextMenu();
        return;
    }
    pressed = true;
    repaint();
}

void ActionButton::mouseUp(const juce::MouseEvent& e)
{
    if (!pressed)
        return;
    pressed = false;
    repaint();
    if (getLocalBounds().contains(e.getPosition()) && onClick)
        onClick();
}

bool ActionButton::keyPressed(const juce::KeyPress& key)
{
    if ((key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey) && onClick)
    {
        onClick();
        return true;
    }
    if (key == juce::KeyPress(juce::KeyPress::F10Key, juce::ModifierKeys::shiftModifier, 0) && onContextMenu)
    {
        onContextMenu();
        return true;
    }
    return false;
}

std::unique_ptr<juce::AccessibilityHandler> ActionButton::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler>(
        *this, juce::AccessibilityRole::button,
        juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press,
                                               [this]
                                               {
                                                   if (onClick)
                                                       onClick();
                                               }));
}

// ================================================================================================
// ParamControl
// ================================================================================================

ParamControl::ParamControl(Ui& u, int parameter, const juce::String& labelText)
    : Control(u), base(parameter), current(parameter), caption(labelText)
{
    setComponentID(toJuce(info().id));
    setAccessibleName(toJuce(info().name));
}

void ParamControl::setLabel(const juce::String& text)
{
    if (caption == text)
        return;
    caption = text;
    repaint();
}

juce::String ParamControl::valueText() const
{
    return toJuce(polysub::valueText(current, position(), ui.values()));
}

bool ParamControl::enterText(const juce::String& text)
{
    const auto x = parseValue(current, text.toStdString(), ui.values());
    if (x)
        setPosition(*x);
    return x.has_value();
}

void ParamControl::refresh()
{
    const int now = isLayerParam(base) ? layerParam(ui.layer(), localOf(base)) : base;
    const bool moved = now != current;
    if (moved)
    {
        current = now;
        setComponentID(toJuce(info().id));
    }
    const double x = position();
    auto text = valueText();
    const bool isTarget = ui.session.isLearning() && ui.session.learnTarget() == current;
    const float glow = isTarget ? ui.pulse : 0.0f;
    if (moved || !juce::exactlyEqual(x, shownPosition) || text != shownText || !juce::exactlyEqual(glow, learning))
    {
        learning = glow;
        shownPosition = x;
        shownText = std::move(text);
        changed();
        repaint();
    }
    setDimmed((isEffective && !isEffective()) || (ui.assignSource() != 0 && !canAssign()));
}

juce::String ParamControl::statusText() const
{
    auto text = toJuce(info().name) + " " + valueText();
    if (info().curveParam >= 0)
        text += ", " + toJuce(curveLabels()[static_cast<size_t>(ui.session.choice(info().curveParam))]).toLowerCase() + " curve";
    if (const int cc = ui.session.settings().controllerOf(current); cc >= 0)
        text += ", CC " + juce::String(cc);
    return text;
}

void ParamControl::mouseDown(const juce::MouseEvent& e)
{
    ignorePress = true;
    auto& s = ui.session;
    if (s.isLearning())
    {
        if (s.learnTarget() < 0)
            s.setLearnTarget(current); // "the next control touched is the target"
        else
            s.cancelLearning();
        return;
    }
    if (e.mods.isPopupMenu())
    {
        ui.showControlMenu(*this);
        return;
    }
    if (ui.assignSource() != 0 && !canAssign())
        return;
    ignorePress = false;
    pressedAt(e);
}

void ParamControl::nudge(double by)
{
    double x = position() + by;
    if (info().isDiscrete())
        x = info().positionOfIndex(choice() + (by > 0 ? 1 : -1));
    ui.session.nudge(current, juce::jlimit(0.0, 1.0, x));
}

void ParamControl::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (ui.assignSource() != 0 || wheel.isInertial)
        return;
    // Some systems turn a vertical wheel sideways while Shift is held.
    const float way = std::abs(wheel.deltaY) >= std::abs(wheel.deltaX) ? wheel.deltaY : wheel.deltaX;
    if (juce::exactlyEqual(way, 0.0f))
        return;
    const double notch = e.mods.isShiftDown() ? 0.001 : 0.01;
    const bool isUp = (way > 0) != wheel.isReversed;
    const bool isList = info().law == Law::Choice;
    nudge((isUp ? 1 : -1) * notch * (isList ? -1 : 1)); // in a list, up is the entry above
}

bool ParamControl::keyPressed(const juce::KeyPress& key)
{
    using K = juce::KeyPress;
    const bool isFine = key.getModifiers().isShiftDown();
    const double step = isFine ? 0.001 : 0.01;
    const int code = key.getKeyCode();
    const bool isList = info().law == Law::Choice;
    if (key.getModifiers().isCommandDown() || key.getModifiers().isAltDown())
        return false;
    if (code == K::F10Key && isFine)
        ui.showControlMenu(*this);
    else if (code == K::upKey)
        nudge(isList ? -step : step);
    else if (code == K::downKey)
        nudge(isList ? step : -step);
    else if (code == K::rightKey)
        nudge(step);
    else if (code == K::leftKey)
        nudge(-step);
    else if (code == K::pageUpKey)
        nudge(0.1);
    else if (code == K::pageDownKey)
        nudge(-0.1);
    else if (code == K::homeKey)
        goToEnd(false);
    else if (code == K::endKey)
        goToEnd(true);
    else if (code == K::deleteKey || code == K::backspaceKey)
        setToDefault();
    else if (code == K::returnKey)
        ui.enterValue(*this);
    else
        return false;
    return true;
}

namespace
{
/** Name and value text of a control for screen readers (AC-N5.1). */
class ParamValue final : public juce::AccessibilityValueInterface
{
public:
    explicit ParamValue(ParamControl& c) : control(c) {}
    bool isReadOnly() const override { return false; }
    double getCurrentValue() const override { return control.position(); }
    juce::String getCurrentValueAsString() const override { return control.valueText(); }
    void setValue(double x) override { control.setPosition(x); }
    void setValueAsString(const juce::String& text) override { control.enterText(text); }
    AccessibleValueRange getRange() const override
    {
        const auto& info = control.info();
        const double step = info.isDiscrete() ? 1.0 / juce::jmax(1, info.numSteps() - 1) : 0.01;
        return { { 0.0, 1.0 }, step };
    }

private:
    ParamControl& control;
};
} // namespace

std::unique_ptr<juce::AccessibilityHandler> ParamControl::createAccessibilityHandler()
{
    juce::AccessibilityActions actions;
    actions.addAction(juce::AccessibilityActionType::showMenu, [this] { ui.showControlMenu(*this); });
    actions.addAction(juce::AccessibilityActionType::press, [this] { keyPressed(juce::KeyPress(juce::KeyPress::returnKey)); });
    if (role() == juce::AccessibilityRole::toggleButton)
        actions.addAction(juce::AccessibilityActionType::toggle, [this] { setPosition(choice() != 0 ? 0 : 1); });
    return std::make_unique<juce::AccessibilityHandler>(*this, role(), std::move(actions),
                                                        juce::AccessibilityHandler::Interfaces { std::make_unique<ParamValue>(*this) });
}

// ================================================================================================
// Knob
// ================================================================================================

Knob::Knob(Ui& u, int parameter, const juce::String& labelText, float diameter, KnobShape shape)
    : ParamControl(u, parameter, labelText),
      destination(isLayerParam(parameter) ? destinationOfParam(localOf(parameter)) : 0),
      size(diameter),
      knobShape(shape)
{
    setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void Knob::refresh()
{
    ParamControl::refresh();
    std::vector<juce::Colour> dots;
    int more = 0;
    bool ring = false;
    double ringValue = 0;
    if (destination != 0)
    {
        std::vector<int> sources;
        for (int n = 0; n < numSlots; ++n)
        {
            const int source = ui.session.choice(ui.at(lp::mx(n, lp::SlotSrc)));
            if (source == 0 || ui.session.choice(ui.at(lp::mx(n, lp::SlotDst))) != destination
                || std::find(sources.begin(), sources.end(), source) != sources.end())
                continue;
            sources.push_back(source);
            if (dots.size() < 4)
                dots.push_back(ui.theme.source[static_cast<size_t>(source)]);
            else
                ++more;
        }
        ring = ui.assignSource() != 0;
        if (const int n = ring ? ui.findSlot(ui.assignSource(), destination) : -1; n >= 0)
            ringValue = ui.session.value(ui.at(lp::mx(n, lp::SlotAmt)));
    }
    if (dots != knob.dots || more != knob.moreDots || ring != knob.hasRing || !juce::exactlyEqual(ringValue, knob.ringAmount))
    {
        knob.dots = std::move(dots);
        knob.moreDots = more;
        knob.hasRing = ring;
        knob.ringAmount = ringValue;
        repaint();
    }
    if (ring)
        knob.ringColour = ui.theme.source[static_cast<size_t>(ui.assignSource())];
    if (shownValue)
        if (auto text = shownValue(); text != knob.value)
        {
            knob.value = std::move(text);
            repaint();
        }
}

void Knob::draw(juce::Graphics& g)
{
    static_cast<ControlState&>(knob) = state();
    knob.position = position();
    knob.isBipolar = info().law == Law::Bip || (info().law == Law::Int && info().a < 0);
    knob.label = label();
    if (!shownValue || shownValue().isEmpty())
        knob.value = valueText();
    look().knob(g, area(), knobShape, size, knob);
}

void Knob::pressedAt(const juce::MouseEvent& e)
{
    lastY = e.position.y;
    dragging = false;
    dragged = position();
    if (ui.assignSource() == 0)
        return;
    assigning = true;
    slotIsNew = false;
    slot = ui.findSlot(ui.assignSource(), destination);
    if (slot < 0)
    {
        slot = ui.findFreeSlot();
        slotIsNew = true;
    }
    if (slot < 0)
    {
        assigning = false;
        ignorePress = true;
        ui.session.setStatus("All 20 slots are in use.");
        return;
    }
    amount = slotIsNew ? 0.0 : ui.session.value(ui.at(lp::mx(slot, lp::SlotAmt)));
}

void Knob::mouseDrag(const juce::MouseEvent& e)
{
    if (ignorePress)
        return;
    const double by = static_cast<double>(lastY - e.position.y) / (e.mods.isShiftDown() ? 2000.0 : 200.0);
    lastY = e.position.y;
    if (juce::exactlyEqual(by, 0.0))
        return;
    pressed = true;
    if (assigning)
    {
        dragAssignment(by);
        return;
    }
    if (!dragging)
    {
        dragging = true;
        ui.session.beginGesture();
    }
    dragged = juce::jlimit(0.0, 1.0, dragged + by);
    setPosition(dragged);
}

void Knob::dragAssignment(double by)
{
    auto& s = ui.session;
    if (!dragging)
    {
        dragging = true;
        s.beginGesture();
        if (slotIsNew)
        {
            const auto set = [&](lp::SlotField f, int value)
            { s.change(ui.at(lp::mx(slot, f)), paramInfo(lp::mx(slot, f)).positionOfIndex(value)); };
            set(lp::SlotSrc, ui.assignSource());
            set(lp::SlotDst, destination);
            set(lp::SlotCurve, 0);
        }
    }
    amount = juce::jlimit(-1.0, 1.0, amount + by);
    const int amountParam = ui.at(lp::mx(slot, lp::SlotAmt));
    s.change(amountParam, paramInfo(amountParam).positionOf(amount));
    amount = juce::exactlyEqual(s.value(amountParam), 0.0) ? 0.0 : amount;
    ui.assignText = toJuce(sourceLabels()[static_cast<size_t>(ui.assignSource())]) + " " + toJuce(arrow) + " "
                    + toJuce(destinationLabels()[static_cast<size_t>(destination)]) + ", "
                    + toJuce(signedText(amount, number3(std::abs(100.0 * amount)))) + " %";
}

void Knob::endAssignment()
{
    auto& s = ui.session;
    if (dragging)
    {
        if (slotIsNew && juce::exactlyEqual(s.value(ui.at(lp::mx(slot, lp::SlotAmt))), 0.0))
            for (const auto f : { lp::SlotSrc, lp::SlotDst, lp::SlotAmt, lp::SlotCurve })
                s.change(ui.at(lp::mx(slot, f)), paramInfo(lp::mx(slot, f)).defaultPosition);
        s.endGesture();
    }
    assigning = false;
    ui.assignText.clear();
}

void Knob::mouseUp(const juce::MouseEvent&)
{
    if (assigning)
        endAssignment();
    else if (dragging)
        ui.session.endGesture();
    dragging = pressed = false;
    repaint();
}

void Knob::mouseDoubleClick(const juce::MouseEvent&)
{
    if (!ignorePress && ui.assignSource() == 0)
        setToDefault();
}

// ================================================================================================
// AmountSlider
// ================================================================================================

void AmountSlider::draw(juce::Graphics& g) { look().slider(g, area(), position(), state()); }

void AmountSlider::pressedAt(const juce::MouseEvent& e)
{
    lastX = e.position.x;
    dragged = position();
}

void AmountSlider::mouseDrag(const juce::MouseEvent& e)
{
    if (ignorePress)
        return;
    const double by = static_cast<double>(e.position.x - lastX) / (e.mods.isShiftDown() ? 2000.0 : 200.0);
    lastX = e.position.x;
    if (juce::exactlyEqual(by, 0.0))
        return;
    if (!dragging)
        ui.session.beginGesture();
    dragging = true;
    dragged = juce::jlimit(0.0, 1.0, dragged + by);
    setPosition(dragged);
}

void AmountSlider::mouseUp(const juce::MouseEvent&)
{
    if (dragging)
        ui.session.endGesture();
    dragging = false;
}

void AmountSlider::mouseDoubleClick(const juce::MouseEvent&)
{
    if (!ignorePress)
        setToDefault();
}

// ================================================================================================
// Toggle, WaveToggle
// ================================================================================================

void Toggle::draw(juce::Graphics& g) { look().toggle(g, area(), label(), state(choice() != 0)); }

void Toggle::pressedAt(const juce::MouseEvent&) { setPosition(choice() != 0 ? 0 : 1); }

bool Toggle::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey || key == juce::KeyPress::returnKey)
    {
        setPosition(choice() != 0 ? 0 : 1);
        return true;
    }
    return ParamControl::keyPressed(key);
}

WaveToggle::WaveToggle(Ui& u, int parameter, const juce::String& labelText, juce::Path i)
    : Toggle(u, parameter, labelText), icon(std::move(i))
{
    setTooltip(labelText);
}

void WaveToggle::draw(juce::Graphics& g) { look().iconButton(g, area(), icon, true, state(choice() != 0)); }

// ================================================================================================
// MultiSwitch
// ================================================================================================

MultiSwitch::MultiSwitch(Ui& u, int parameter, const juce::String& labelText, juce::StringArray partNames)
    : ParamControl(u, parameter, labelText), names(std::move(partNames))
{
    if (names.isEmpty() && info().labels != nullptr)
        for (const auto& l : *info().names)
            names.add(toJuce(l));
}

juce::Rectangle<int> MultiSwitch::partArea(int part) const
{
    const int n = names.size();
    const int gap = 2, border = separate || !icons.empty() ? 0 : 2;
    const auto inner = getLocalBounds().reduced(border);
    const int left = inner.getX() + part * (inner.getWidth() + gap) / n;
    const int right = inner.getX() + (part + 1) * (inner.getWidth() + gap) / n - gap;
    return { left, inner.getY(), right - left, inner.getHeight() };
}

int MultiSwitch::partAt(juce::Point<int> p) const
{
    for (int i = 0; i < names.size(); ++i)
        if (p.x < partArea(i).getRight() + 1)
            return i;
    return names.size() - 1;
}

void MultiSwitch::draw(juce::Graphics& g)
{
    const bool buttons = separate || !icons.empty();
    if (!buttons || learning > 0 || showsFocus)
        look().switchTrough(g, area(), state());
    for (int i = 0; i < names.size(); ++i)
    {
        ControlState s;
        s.isOn = i == choice();
        s.isHovered = isMouseOver() && i == hoveredPart;
        const auto part = partArea(i).toFloat();
        if (!icons.empty())
            look().iconButton(g, part, icons[static_cast<size_t>(i)], true, s);
        else if (separate)
            look().toggle(g, part, names[i], s);
        else
            look().switchPart(g, part, names[i], s);
    }
    if (showsFocus)
        look().focusRing(g, area());
}

void MultiSwitch::pressedAt(const juce::MouseEvent& e) { setPosition(info().positionOfIndex(partAt(e.getPosition()))); }

void MultiSwitch::mouseMove(const juce::MouseEvent& e)
{
    if (const int p = partAt(e.getPosition()); p != hoveredPart)
    {
        hoveredPart = p;
        repaint();
    }
}

void MultiSwitch::mouseExit(const juce::MouseEvent& e)
{
    hoveredPart = -1;
    ParamControl::mouseExit(e);
}

juce::String MultiSwitch::getTooltip()
{
    if ((icons.empty() && !separate) || hoveredPart < 0 || info().labels == nullptr)
        return ParamControl::getTooltip();
    return toJuce((*info().names)[static_cast<size_t>(hoveredPart)]);
}

// ================================================================================================
// Selector, FilterModeSelector, CharacterSelector, CurveButton
// ================================================================================================

Selector::Selector(Ui& u, int parameter, const juce::String& labelText, int widthOfCaption)
    : ParamControl(u, parameter, labelText), captionWidth(widthOfCaption)
{
}

juce::String Selector::entry(int i) const
{
    return entryText ? entryText(i) : toJuce((*info().names)[static_cast<size_t>(i)]);
}

std::vector<int> Selector::listed() const
{
    std::vector<int> all(static_cast<size_t>(info().numSteps()));
    std::iota(all.begin(), all.end(), 0);
    return all;
}

void Selector::draw(juce::Graphics& g)
{
    auto box = area();
    if (captionWidth > 0)
    {
        g.setColour(ui.theme.textSecondary);
        g.setFont(ui.theme.font(Weight::Regular, ui.theme.labelSize));
        g.drawText(label(), box.removeFromLeft(static_cast<float>(captionWidth)), juce::Justification::centredLeft, true);
    }
    look().selector(g, box, entry(shownChoice()), state());
}

void Selector::openList()
{
    std::vector<MenuItem> items;
    for (const int i : listed())
        items.push_back(i == divider ? MenuItem::divider() : MenuItem { entry(i), [this, i] { setPosition(info().positionOfIndex(i)); }, i == shownChoice() });
    ui.showMenu(ui.canvas.getLocalArea(this, getLocalBounds().withTrimmedLeft(captionWidth)), std::move(items), getTitle());
}

void Selector::pressedAt(const juce::MouseEvent&) { openList(); }

bool Selector::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey)
    {
        openList();
        return true;
    }
    return ParamControl::keyPressed(key);
}

int FilterModeSelector::shownChoice() const { return resolveFilter(ui.session.choice(ui.at(lp::fltStyle)), choice()).mode; }

std::vector<int> FilterModeSelector::listed() const
{
    auto [list, extended] = filterModes(ui.session.choice(ui.at(lp::fltStyle)));
    if (!extended.empty())
        list.push_back(divider);
    list.insert(list.end(), extended.begin(), extended.end());
    return list;
}

std::vector<int> FilterModeSelector::playable() const
{
    auto list = listed();
    std::erase(list, divider);
    return list;
}

void FilterModeSelector::nudge(double by)
{
    const auto list = playable();
    const auto at = std::find(list.begin(), list.end(), shownChoice()) - list.begin() + (by > 0 ? 1 : -1);
    if (at >= 0 && at < static_cast<std::ptrdiff_t>(list.size()))
        ui.session.nudge(index(), info().positionOfIndex(list[static_cast<size_t>(at)]));
}

void FilterModeSelector::goToEnd(bool isLast)
{
    const auto list = playable();
    ui.session.nudge(index(), info().positionOfIndex(isLast ? list.back() : list.front()));
}

juce::String FilterModeSelector::statusText() const
{
    const auto text = ParamControl::statusText();
    return shownChoice() == choice() ? text : text + ", closest to " + entry(choice());
}

CharacterSelector::CharacterSelector(Ui& u, int parameter, const juce::String& stageName)
    : ParamControl(u, parameter, stageName + " character"), stage(stageName)
{
    changed();
}

void CharacterSelector::changed()
{
    setAccessibleName(stage + " character: " + valueText() + ", in the style of the " + styleTexts(choice()).reference);
}

juce::String CharacterSelector::statusText() const
{
    auto text = stage + " character " + valueText() + ", " + styleTexts(choice()).reference;
    if (const int cc = ui.session.settings().controllerOf(index()); cc >= 0)
        text += ", CC " + juce::String(cc);
    return text;
}

void CharacterSelector::draw(juce::Graphics& g) { look().characterButton(g, area(), valueText(), state()); }
void CharacterSelector::openChooser() { ui.openCharacterChooser(localOf(index()), stage); }
void CharacterSelector::pressedAt(const juce::MouseEvent&) { openChooser(); }

bool CharacterSelector::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey)
    {
        openChooser();
        return true;
    }
    return ParamControl::keyPressed(key);
}

CurveButton::CurveButton(Ui& u, int curveParameter, int depthParameter, const juce::String& textBefore)
    : ParamControl(u, curveParameter, textBefore), depthLocal(localOf(depthParameter)), prefix(textBefore)
{
}

void CurveButton::draw(juce::Graphics& g) { look().plainButton(g, area(), buttonText(), state()); }
void CurveButton::pressedAt(const juce::MouseEvent&) { ui.openCurveDialog(ui.at(depthLocal)); }

bool CurveButton::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::returnKey || key == juce::KeyPress::spaceKey)
    {
        ui.openCurveDialog(ui.at(depthLocal));
        return true;
    }
    return ParamControl::keyPressed(key);
}

// ================================================================================================
// Small parts
// ================================================================================================

Caption::Caption(Ui& u, const juce::String& t, Weight w, float s, bool isSecondary, juce::Justification j)
    : ui(u), words(t), weight(w), size(s), colour(isSecondary ? u.theme.textSecondary : u.theme.text), justification(j)
{
    setInterceptsMouseClicks(false, false);
    setTitle(t);
}

void Caption::setText(const juce::String& t)
{
    if (words == t)
        return;
    words = t;
    setTitle(t);
    repaint();
}

void Caption::setColour(juce::Colour c)
{
    if (colour == c)
        return;
    colour = c;
    repaint();
}

void Caption::paint(juce::Graphics& g)
{
    g.setColour(colour);
    g.setFont(ui.theme.font(weight, size));
    const auto lineHeight = 1.3f * size;
    if (static_cast<float>(getHeight()) >= 2 * lineHeight)
        g.drawFittedText(words, getLocalBounds(), justification, static_cast<int>(static_cast<float>(getHeight()) / lineHeight), 1.0f);
    else
        g.drawText(words, getLocalBounds(), justification, true);
}

std::unique_ptr<juce::TextEditor> makeTextField(Ui& ui, const juce::String& name, int maximumLength)
{
    auto field = std::make_unique<juce::TextEditor>(name);
    const auto& t = ui.theme;
    field->setTitle(name);
    field->setFont(t.font(Weight::Regular, t.headingSize));
    field->setColour(juce::TextEditor::backgroundColourId, t.inset);
    field->setColour(juce::TextEditor::textColourId, t.text);
    field->setColour(juce::TextEditor::outlineColourId, t.line);
    field->setColour(juce::TextEditor::focusedOutlineColourId, t.accentHighlight);
    field->setColour(juce::TextEditor::highlightColourId, t.accent);
    field->setColour(juce::TextEditor::highlightedTextColourId, t.text);
    field->setColour(juce::CaretComponent::caretColourId, t.accentHighlight);
    field->setIndents(8, 0);
    field->setJustification(juce::Justification::centredLeft);
    field->setSelectAllWhenFocused(true);
    field->setPopupMenuEnabled(false);
    field->setInputRestrictions(maximumLength);
    return field;
}

juce::Path waveIcon(Wave wave)
{
    juce::Path p;
    const auto line = [&p](std::initializer_list<juce::Point<float>> points)
    {
        p.startNewSubPath(*points.begin());
        for (const auto* q = points.begin() + 1; q != points.end(); ++q)
            p.lineTo(*q);
    };
    switch (wave)
    {
        case Wave::SawUp: line({ { 0, 12 }, { 9, 0 }, { 9, 12 }, { 18, 0 }, { 18, 12 } }); break;
        case Wave::SawDown: line({ { 0, 12 }, { 0, 0 }, { 9, 12 }, { 9, 0 }, { 18, 12 } }); break;
        case Wave::Pulse: line({ { 0, 12 }, { 0, 0 }, { 4, 0 }, { 4, 12 }, { 11, 12 }, { 11, 0 }, { 15, 0 }, { 15, 12 }, { 18, 12 } }); break;
        case Wave::Square: line({ { 0, 12 }, { 0, 0 }, { 6, 0 }, { 6, 12 }, { 12, 12 }, { 12, 0 }, { 18, 0 }, { 18, 12 } }); break;
        case Wave::Triangle: line({ { 0, 12 }, { 4.5f, 0 }, { 9, 12 }, { 13.5f, 0 }, { 18, 12 } }); break;
        case Wave::Sine:
            p.startNewSubPath(0, 6);
            p.cubicTo(3, -3, 6, -3, 9, 6);
            p.cubicTo(12, 15, 15, 15, 18, 6);
            break;
        case Wave::Random: line({ { 0, 8 }, { 4, 8 }, { 4, 2 }, { 8, 2 }, { 8, 11 }, { 12, 11 }, { 12, 5 }, { 15, 5 }, { 15, 0 }, { 18, 0 } }); break;
        case Wave::Noise: line({ { 0, 6 }, { 2, 1 }, { 4, 10 }, { 6, 4 }, { 8, 12 }, { 10, 0 }, { 12, 9 }, { 14, 3 }, { 16, 11 }, { 18, 5 } }); break;
        case Wave::Sample:
            line({ { 0, 12 }, { 5, 12 }, { 5, 7 }, { 11, 7 }, { 11, 2 }, { 18, 2 } });
            p.startNewSubPath(5, 0);
            p.lineTo(5, 3);
            break;
    }
    return p;
}
