#include "Overlays.h"

#include "Graphs.h"
#include "Patch.h"
#include "Styles.h"

#include <cmath>

using namespace polysub;

namespace
{
constexpr int canvasWidth = 1280, canvasHeight = 800;
constexpr int padding = 20;

/** The values of the patch with one parameter changed. */
class Changed final : public PositionSource
{
public:
    Changed(const PositionSource& s, int i, double x) : source(s), index(i), changed(x) {}
    double position(int i) const override { return i == index ? changed : source.position(i); }

private:
    const PositionSource& source;
    int index;
    double changed;
};

juce::String ellipsis(const char* text) { return juce::String(text) + juce::String::fromUTF8("\xe2\x80\xa6"); }
} // namespace

// ================================================================================================
// Overlay
// ================================================================================================

Overlay::Overlay(Ui& u, const juce::String& title, bool isDialog) : ui(u), titleText(title), dialog(isDialog)
{
    setTitle(title);
    setBounds(0, 0, canvasWidth, canvasHeight);
    setWantsKeyboardFocus(true);
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
}

void Overlay::setBox(int width, int height)
{
    boxArea = { (canvasWidth - width) / 2, (canvasHeight - height) / 2, width, height };
}

void Overlay::paint(juce::Graphics& g)
{
    if (dialog)
        g.fillAll(ui.theme.veil);
    ui.look->dialog(g, boxArea.toFloat());
}

void Overlay::mouseDown(const juce::MouseEvent& e)
{
    if (!boxArea.contains(e.getPosition()))
        dismiss();
}

bool Overlay::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        dismiss();
        return true;
    }
    return false;
}

void Overlay::dismiss()
{
    if (onDismiss)
        onDismiss();
    close();
}

void Overlay::refresh()
{
    forEachControl(*this, [](Control& c) { c.refresh(); });
}

void Overlay::addTitleRow(bool hasClose)
{
    auto row = boxArea.reduced(padding, 16).removeFromTop(30);
    if (hasClose)
        keep(std::make_unique<ActionButton>(ui, "Close", [this] { dismiss(); })).setBounds(row.removeFromRight(64).reduced(0, 1));
    titleCaption = &keep(std::make_unique<Caption>(ui, titleText, Weight::SemiBold, ui.theme.dialogTitleSize, false));
    titleCaption->setBounds(row);
}

// ================================================================================================
// MenuList
// ================================================================================================

class MenuList::Item final : public juce::Component
{
public:
    Item(MenuList& m, int i) : menu(m), index(i)
    {
        setTitle(menu.list[static_cast<size_t>(i)].text);
        setWantsKeyboardFocus(false);
        setMouseClickGrabsKeyboardFocus(false);
        setAccessible(!menu.list[static_cast<size_t>(i)].isDivider);
    }
    void paint(juce::Graphics& g) override
    {
        const auto& t = menu.ui.theme;
        const auto& item = menu.list[static_cast<size_t>(index)];
        auto area = getLocalBounds().toFloat();
        if (item.isDivider)
        {
            g.setColour(t.lineStrong);
            g.drawLine(area.getX(), area.getCentreY(), area.getRight(), area.getCentreY(), t.hairline);
            return;
        }
        const bool isLit = menu.highlighted == index;
        if (item.isTicked || isLit)
        {
            g.setColour(isLit ? t.raisedHover : t.accent);
            g.fillRoundedRectangle(area, t.controlRadius);
        }
        area.reduce(8, 0);
        if (!item.dot.isTransparent())
            menu.ui.look->sourceDot(g, { area.removeFromLeft(3 * t.dotSize).getX() + t.dotSize, area.getCentreY() }, 1.8f * t.dotSize, item.dot);
        g.setColour(item.isHeader ? t.textSecondary : t.text);
        g.setFont(t.font(item.isHeader || item.isTicked ? Weight::SemiBold : Weight::Regular, t.buttonSize));
        g.drawText(item.text, area, juce::Justification::centredLeft, true);
    }
    void mouseEnter(const juce::MouseEvent&) override { menu.highlight(index); }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (getLocalBounds().contains(e.getPosition()))
            menu.pick(index);
    }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
    {
        return std::make_unique<juce::AccessibilityHandler>(
            *this, juce::AccessibilityRole::menuItem,
            juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, [this] { menu.pick(index); }));
    }

private:
    MenuList& menu;
    const int index;
};

MenuList::MenuList(Ui& u, juce::Rectangle<int> next, std::vector<MenuItem> menuItems, const juce::String& title)
    : Overlay(u, title, false), list(std::move(menuItems))
{
    constexpr int rowHeight = 26, dividerHeight = 9, border = 6, mostRows = 20;
    const int count = static_cast<int>(list.size());
    const int columns = (count + mostRows - 1) / mostRows;
    rows = (count + columns - 1) / juce::jmax(1, columns);
    const auto font = ui.theme.font(Weight::SemiBold, ui.theme.buttonSize);
    float widest = 0;
    for (const auto& item : list)
        widest = juce::jmax(widest, juce::GlyphArrangement::getStringWidth(font, item.text) + (item.dot.isTransparent() ? 0.0f : 3 * ui.theme.dotSize));
    const int columnWidth = juce::jmax(static_cast<int>(widest) + 24, columns == 1 ? next.getWidth() - 2 * border : 0);
    const auto heightOf = [&](int i) { return list[static_cast<size_t>(i)].isDivider ? dividerHeight : rowHeight; };
    int tallest = 0;
    for (int i = 0, column = 0; i < count; ++i)
    {
        column = i % rows == 0 ? heightOf(i) : column + heightOf(i);
        tallest = juce::jmax(tallest, column);
    }
    const int width = columns * columnWidth + 2 * border, height = tallest + 2 * border;
    const int y = next.getBottom() + 2 + height <= canvasHeight ? next.getBottom() + 2 : juce::jmax(0, next.getY() - 2 - height);
    setBox({ juce::jlimit(0, canvasWidth - width, next.getX()), juce::jmin(y, canvasHeight - height), width, height });
    for (int i = 0, top = 0; i < count; ++i)
    {
        top = i % rows == 0 ? boxArea.getY() + border : top;
        keep(std::make_unique<Item>(*this, i)).setBounds(boxArea.getX() + border + (i / rows) * columnWidth, top, columnWidth, heightOf(i));
        top += heightOf(i);
        if (list[static_cast<size_t>(i)].isTicked)
            highlighted = i;
    }
}

void MenuList::paint(juce::Graphics& g) { Overlay::paint(g); }

void MenuList::highlight(int i)
{
    highlighted = list[static_cast<size_t>(i)].isHeader ? -1 : i;
    repaint();
}

void MenuList::step(int by)
{
    const int count = static_cast<int>(list.size());
    int i = highlighted < 0 ? (by > 0 ? -1 : count) : highlighted;
    do
        i += by;
    while (i >= 0 && i < count && list[static_cast<size_t>(i)].isHeader);
    if (i >= 0 && i < count)
        highlight(i);
}

bool MenuList::keyPressed(const juce::KeyPress& key)
{
    using K = juce::KeyPress;
    if (key == K::downKey)
        step(1);
    else if (key == K::upKey)
        step(-1);
    else if (key == K::rightKey)
        step(rows);
    else if (key == K::leftKey)
        step(-rows);
    else if (key == K::returnKey || key == K::spaceKey)
        pick(highlighted);
    else
        return Overlay::keyPressed(key);
    return true;
}

void MenuList::pick(int i)
{
    if (i < 0 || list[static_cast<size_t>(i)].isHeader)
        return;
    const auto action = list[static_cast<size_t>(i)].action;
    close();
    if (action)
        action();
}

// ================================================================================================
// MessageBox, ValueEntry
// ================================================================================================

MessageBox::MessageBox(Ui& u, const juce::String& text, const juce::String& button, std::function<void()> action)
    : Overlay(u, text), words(text)
{
    constexpr int width = 440;
    const auto font = ui.theme.font(Weight::Regular, ui.theme.headingSize);
    const int textWidth = width - 2 * padding;
    const int lines = juce::jmax(1, static_cast<int>(std::ceil(1.1f * juce::GlyphArrangement::getStringWidth(font, text) / static_cast<float>(textWidth))));
    const int textHeight = lines * static_cast<int>(1.4f * ui.theme.headingSize);
    setBox(width, textHeight + 28 + 16 + 2 * padding);
    auto area = boxArea.reduced(padding);
    keep(std::make_unique<Caption>(ui, text, Weight::Regular, ui.theme.headingSize, false)).setBounds(area.removeFromTop(textHeight));
    auto row = area.removeFromBottom(28);
    const auto add = [&](const juce::String& name, std::function<void()> does)
    {
        auto& b = keep(std::make_unique<ActionButton>(ui, name, std::move(does)));
        b.setBounds(row.removeFromRight(80));
        row.removeFromRight(8);
        buttons.push_back(&b);
    };
    if (action == nullptr)
    {
        add("OK", [this] { close(); });
        return;
    }
    add("Cancel", [this] { dismiss(); });
    add(button,
        [this, does = std::move(action)]
        {
            close();
            does();
        });
}

ValueEntry::ValueEntry(Ui& u, ParamControl& control) : Overlay(u, toJuce(control.info().name), false)
{
    constexpr int width = 200, height = 76;
    const auto next = ui.canvas.getLocalArea(&control, control.getLocalBounds());
    const int y = next.getBottom() + 4 + height <= canvasHeight ? next.getBottom() + 4 : next.getY() - 4 - height;
    setBox({ juce::jlimit(0, canvasWidth - width, next.getCentreX() - width / 2), y, width, height });
    auto area = boxArea.reduced(10);
    keep(std::make_unique<Caption>(ui, titleText, Weight::Regular, ui.theme.labelSize)).setBounds(area.removeFromTop(20));
    field = &keep(makeTextField(ui, "Value", 40));
    field->setBounds(area.removeFromTop(30));
    field->setText(control.valueText(), false);
    field->selectAll();
    const juce::Component::SafePointer<ParamControl> safe(&control);
    field->onReturnKey = [this, safe]
    {
        if (safe != nullptr)
            safe->enterText(field->getText());
        close();
    };
    field->onEscapeKey = [this] { dismiss(); };
}

// ================================================================================================
// CharacterChooser
// ================================================================================================

CharacterChooser::Card::Card(Ui& u, int local, int cardStyle, std::function<void()> choose)
    : Control(u), style(cardStyle), stageParameter(local), onChoose(std::move(choose))
{
    for (int n = 0; n < numEnvs; ++n)
        if (local == lp::env(n, lp::EnvStyle))
        {
            stageKind = Kind::Envelope;
            stageNumber = n;
        }
    for (int n = 0; n < numLfos; ++n)
        if (local == lp::lfo(n, lp::LfoStyle))
        {
            stageKind = Kind::Lfo;
            stageNumber = n;
        }
    if (local == lp::fltStyle)
        stageKind = Kind::Filter;
    const auto& t = styleTexts(style);
    setAccessibleName(juce::String(t.label) + ", " + t.reference + ". " + sentence() + ". " + facts());
}

juce::String CharacterChooser::Card::sentence() const
{
    const auto& t = styleTexts(style);
    switch (stageKind)
    {
        case Kind::Filter: return t.filter;
        case Kind::Envelope: return t.envelope;
        case Kind::Lfo: return t.lfo;
        case Kind::Oscillator: break;
    }
    return t.oscillator;
}

juce::String CharacterChooser::Card::facts() const
{
    auto& s = ui.session;
    switch (stageKind)
    {
        case Kind::Filter: return styleTexts(style).filterFact;
        case Kind::Envelope:
            return "Attack to " + toJuce(timeText(envAttackTime(style, 1))) + ", here "
                   + toJuce(timeText(envAttackTime(style, s.position(ui.at(lp::env(stageNumber, lp::EnvAttack))))));
        case Kind::Lfo:
            return toJuce(frequencyText(lfoRateHz(style, 0))) + " to " + toJuce(frequencyText(lfoRateHz(style, 1))) + ", here "
                   + toJuce(frequencyText(lfoRateHz(style, s.position(ui.at(lp::lfo(stageNumber, lp::LfoRate))))));
        case Kind::Oscillator: break;
    }
    const double drift = oscStyle(style).drift;
    return drift > 0 ? "Drift " + toJuce(plusMinus) + toJuce(number3(drift)) + " cents" : juce::String("Drift none");
}

juce::Path CharacterChooser::Card::drawing(juce::Rectangle<float> size) const
{
    auto& s = ui.session;
    const float w = size.getWidth(), h = size.getHeight();
    juce::Path p;
    switch (stageKind)
    {
        case Kind::Filter: p = graphs::response(s.values(), ui.layer(), style, w, h); break;
        case Kind::Envelope:
            p = graphs::EnvelopeShape(s.values(), ui.layer(), stageNumber, style, static_cast<double>(w), static_cast<double>(h)).line();
            break;
        case Kind::Lfo:
        {
            const double hz = lfoRateHz(style, s.position(ui.at(lp::lfo(stageNumber, lp::LfoRate))));
            p = graphs::lfoWave(style, s.choice(ui.at(lp::lfo(stageNumber, lp::LfoWave))), juce::jlimit(0.4, 14.0, 1.6 * std::sqrt(hz)), 1, 0, w, h);
            break;
        }
        case Kind::Oscillator: break;
    }
    p.applyTransform(juce::AffineTransform::translation(size.getPosition()));
    return p;
}

void CharacterChooser::Card::draw(juce::Graphics& g)
{
    const auto& t = ui.theme;
    const auto& texts = styleTexts(style);
    const bool isCurrent = ui.session.choice(ui.at(stageParameter)) == style;
    look().card(g, area(), state(isCurrent));
    auto inner = area().reduced(16, 10);
    auto top = inner.removeFromTop(22);
    g.setColour(t.text);
    g.setFont(t.font(Weight::SemiBold, t.headingSize));
    g.drawText(texts.label, top.removeFromLeft(36), juce::Justification::centredLeft, false);
    g.setColour(isCurrent ? t.text : t.textSecondary);
    g.setFont(t.font(Weight::Regular, t.valueSize));
    g.drawText(texts.reference, top, juce::Justification::centredLeft, true);
    if (hasDrawing())
    {
        inner.removeFromTop(4);
        const auto picture = inner.removeFromTop(64).withWidth(230);
        look().inset(g, picture);
        const juce::Graphics::ScopedSaveState saved(g);
        g.reduceClipRegion(picture.getSmallestIntegerContainer());
        if (stageKind == Kind::Lfo)
        {
            const int wave = ui.session.choice(ui.at(lp::lfo(stageNumber, lp::LfoWave)));
            const float zero = picture.getY() + graphs::lfoZeroLine(style, wave, picture.getHeight());
            g.setColour(t.line);
            g.drawLine(picture.getX(), zero, picture.getRight(), zero, t.hairline);
        }
        const auto source = stageKind == Kind::Envelope ? SrcEnv1 + stageNumber : SrcLfo1 + stageNumber;
        g.setColour(stageKind == Kind::Filter ? t.accentHighlight : t.source[static_cast<size_t>(source)]);
        g.strokePath(drawing(picture), juce::PathStrokeType(t.iconLine));
    }
    inner.removeFromTop(4);
    g.setColour(t.text);
    g.setFont(t.font(Weight::Regular, t.valueSize));
    g.drawFittedText(sentence(), inner.removeFromTop(34).toNearestInt(), juce::Justification::centredLeft, 2, 1.0f);
    g.setColour(isCurrent ? t.text : t.textSecondary);
    g.setFont(t.font(Weight::Regular, t.labelSize));
    g.drawText(facts(), inner.removeFromTop(18), juce::Justification::centredLeft, true);
}

void CharacterChooser::Card::mouseUp(const juce::MouseEvent& e)
{
    if (getLocalBounds().contains(e.getPosition()))
        onChoose();
}

bool CharacterChooser::Card::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::returnKey && key != juce::KeyPress::spaceKey)
        return false;
    onChoose();
    return true;
}

std::unique_ptr<juce::AccessibilityHandler> CharacterChooser::Card::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler>(
        *this, juce::AccessibilityRole::radioButton,
        juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, [this] { onChoose(); }));
}

CharacterChooser::CharacterChooser(Ui& u, int local, const juce::String& stage)
    : Overlay(u, stage + " character"), parameter(local)
{
    const bool isOscillator = stage.startsWith("Osc");
    const int cardHeight = isOscillator ? 106 : 170, gap = 12;
    setBox(872, 3 * cardHeight + 2 * gap + 62 + 48);
    addTitleRow();
    const int width = (boxArea.getWidth() - 2 * padding - 2 * gap) / 3;
    for (int i = 0; i < numStyles; ++i)
    {
        auto& card = keep(std::make_unique<Card>(ui, local, i,
                                                 [this, i]
                                                 {
                                                     ui.session.change(ui.at(parameter), paramInfo(parameter).positionOfIndex(i));
                                                     close();
                                                 }));
        card.setBounds(boxArea.getX() + padding + (i % 3) * (width + gap), boxArea.getY() + 62 + (i / 3) * (cardHeight + gap), width, cardHeight);
        cards.push_back(&card);
    }
    keep(std::make_unique<Caption>(ui, footer, Weight::Regular, ui.theme.valueSize))
        .setBounds(boxArea.getX() + padding, boxArea.getBottom() - 38, boxArea.getWidth() - 2 * padding, 24);
}

void CharacterChooser::refresh()
{
    for (auto* card : cards)
        card->repaint();
}

juce::Component* CharacterChooser::firstFocus()
{
    return cards[static_cast<size_t>(ui.session.choice(ui.at(parameter)))];
}

// ================================================================================================
// CurveDialog
// ================================================================================================

CurveDialog::CurveCard::CurveCard(Ui& u, CurveDialog& d, int cardCurve) : Control(u), curve(cardCurve), dialog(d)
{
    setAccessibleName(toJuce(curveLabels()[static_cast<size_t>(curve)]));
}

void CurveDialog::CurveCard::draw(juce::Graphics& g)
{
    const auto& t = ui.theme;
    look().card(g, area(), state(ui.session.choice(dialog.curveParameter) == curve));
    auto inner = area().reduced(14, 10);
    g.setColour(t.text);
    g.setFont(t.font(Weight::SemiBold, t.headingSize));
    g.drawText(toJuce(curveLabels()[static_cast<size_t>(curve)]), inner.removeFromTop(22), juce::Justification::centredLeft, false);
    const auto depthRow = inner.removeFromBottom(24);
    const auto picture = inner.withTrimmedTop(6).withTrimmedBottom(6);
    look().inset(g, picture);
    const auto plot = picture.reduced(8);
    auto line = graphs::depthCurve(curve, plot.getWidth(), plot.getHeight());
    line.applyTransform(juce::AffineTransform::translation(plot.getPosition()));
    g.setColour(t.accentHighlight);
    g.strokePath(line, juce::PathStrokeType(t.graphLine));
    const double x = ui.session.position(dialog.depth);
    look().sourceDot(g,
                     { plot.getX() + plot.getWidth() * static_cast<float>(x), plot.getBottom() - plot.getHeight() * static_cast<float>(curvePow(x, curve)) },
                     2 * t.handleRadius, t.text);
    g.setColour(t.text);
    g.setFont(t.font(Weight::Medium, t.headingSize));
    g.drawText(dialog.depthText(curve), depthRow, juce::Justification::centredLeft, false);
}

void CurveDialog::CurveCard::mouseUp(const juce::MouseEvent& e)
{
    if (getLocalBounds().contains(e.getPosition()))
        ui.session.change(dialog.curveParameter, paramInfo(dialog.curveParameter).positionOfIndex(curve));
}

bool CurveDialog::CurveCard::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::returnKey && key != juce::KeyPress::spaceKey)
        return false;
    ui.session.change(dialog.curveParameter, paramInfo(dialog.curveParameter).positionOfIndex(curve));
    return true;
}

std::unique_ptr<juce::AccessibilityHandler> CurveDialog::CurveCard::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler>(
        *this, juce::AccessibilityRole::radioButton,
        juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press,
                                               [this] { keyPressed(juce::KeyPress(juce::KeyPress::returnKey)); }));
}

CurveDialog::CurveDialog(Ui& u, int depthParameter)
    : Overlay(u, "Fader curve: " + toJuce(paramInfo(depthParameter).name)), depth(depthParameter), curveParameter(paramInfo(depthParameter).curveParam)
{
    setBox(760, 300);
    addTitleRow();
    auto area = boxArea.reduced(padding).withTrimmedTop(42);
    note = &keep(std::make_unique<Caption>(ui, line(), Weight::Regular, ui.theme.valueSize));
    note->setBounds(area.removeFromBottom(24));
    area.removeFromBottom(8);
    group = std::make_unique<juce::Component>();
    group->setTitle(toJuce(paramInfo(curveParameter).name));
    if (localOf(curveParameter) == lp::vibCurve)
        group->setComponentID(toJuce(paramInfo(curveParameter).id));
    group->setBounds(area);
    addAndMakeVisible(*group);
    const int gap = 10, width = (area.getWidth() - 3 * gap) / 4;
    for (int i = 0; i < 4; ++i)
    {
        auto card = std::make_unique<CurveCard>(ui, *this, i);
        card->setBounds(i * (width + gap), 0, width, area.getHeight());
        group->addAndMakeVisible(*card);
        cards.push_back(card.get());
        parts.push_back(std::move(card));
    }
}

juce::Component* CurveDialog::firstFocus() { return cards[static_cast<size_t>(ui.session.choice(curveParameter))]; }

juce::String CurveDialog::line() const
{
    return "The fader stays at " + juce::String(10 * ui.session.position(depth), 1) + " of 10. The depth changes.";
}

juce::String CurveDialog::depthText(int curve) const
{
    const Changed values(ui.session.values(), curveParameter, paramInfo(curveParameter).positionOfIndex(curve));
    return toJuce(valueText(depth, ui.session.position(depth), values));
}

void CurveDialog::refresh()
{
    note->setText(line());
    for (auto* card : cards)
        card->repaint();
}

// ================================================================================================
// SaveDialog
// ================================================================================================

SaveDialog::SaveDialog(Ui& u, const PresetEntry* renamed)
    : Overlay(u, renamed != nullptr ? "Rename preset" : "Save preset"), entry(renamed != nullptr ? *renamed : PresetEntry {}), renames(renamed != nullptr)
{
    const auto& texts = ui.session.texts();
    setBox(460, renames ? 170 : 320);
    addTitleRow(false);
    auto area = boxArea.reduced(padding).withTrimmedTop(40);
    const auto addRow = [&](const juce::String& name)
    {
        auto row = area.removeFromTop(30);
        area.removeFromTop(10);
        keep(std::make_unique<Caption>(ui, name, Weight::Regular, ui.theme.valueSize)).setBounds(row.removeFromLeft(80));
        return row;
    };
    const auto addField = [&](const juce::String& name, int length, const juce::String& text)
    {
        auto& f = keep(makeTextField(ui, name, length));
        f.setBounds(addRow(name));
        f.setText(text, false);
        f.onReturnKey = [this] { save(false); };
        f.onEscapeKey = [this] { dismiss(); };
        return &f;
    };
    nameField = addField("Name", maxNameLength, renames ? entry.name : texts.name);
    nameField->onTextChange = [this] { refresh(); };
    nameField->selectAll();
    if (!renames)
    {
        const auto row = addRow("Category");
        categoryButton = &keep(std::make_unique<ActionButton>(ui, texts.category, nullptr));
        categoryButton->setBounds(row.withWidth(160).reduced(0, 1));
        categoryButton->onClick = [this]
        {
            std::vector<MenuItem> items;
            for (const auto& c : categoryLabels())
                items.push_back({ toJuce(c), [this, c] { categoryButton->setText(toJuce(c)); }, categoryButton->text() == toJuce(c) });
            ui.showMenu(categoryButton->getBounds(), std::move(items), "Category");
        };
        authorField = addField("Author", maxAuthorLength, texts.author);
        commentField = addField("Comment", maxCommentLength, texts.comment);
    }
    auto row = juce::Rectangle<int>(boxArea).reduced(padding).removeFromBottom(28);
    saveButton = &keep(std::make_unique<ActionButton>(ui, "Save", [this] { save(false); }));
    auto& cancel = keep(std::make_unique<ActionButton>(ui, "Cancel", [this] { dismiss(); }));
    cancel.setBounds(row.removeFromRight(80));
    row.removeFromRight(8);
    saveButton->setBounds(row.removeFromRight(80));
    refresh();
}

void SaveDialog::refresh()
{
    const bool canSave = nameField->getText().trim().isNotEmpty();
    saveButton->setEnabled(canSave);
    saveButton->setFaded(!canSave);
}

void SaveDialog::save(bool replace)
{
    const auto name = nameField->getText().trim();
    if (name.isEmpty())
        return;
    const auto result = renames ? ui.session.renamePreset(entry, name, replace)
                                : ui.session.savePreset({ name, categoryButton->text(), authorField->getText(), commentField->getText() }, replace);
    if (result == Session::SaveResult::Saved)
        close();
    else if (result == Session::SaveResult::Exists)
        ui.ask("A preset named '" + name + "' already exists.", "Replace", [this] { save(true); });
    else
        ui.showMessage("PolySub cannot write to " + places::presetFolder().getFullPathName() + ". The preset was not saved.");
}

// ================================================================================================
// SettingsDialog
// ================================================================================================

/** The master tune: a setting and not a parameter. */
class SettingsDialog::TuneKnob final : public Control
{
public:
    explicit TuneKnob(Ui& u) : Control(u) { setAccessibleName("Master tune"); }
    juce::String text() const
    {
        const double cents = ui.session.settings().masterTune;
        return toJuce(signedText(cents, centsText(std::abs(cents))));
    }
    juce::String statusText() const override { return "Master tune " + text(); }
    void set(double cents)
    {
        ui.session.changeSettings([cents](Settings& s) { s.masterTune = juce::jlimit(-100.0, 100.0, cents); });
        repaint();
    }
    void mouseDown(const juce::MouseEvent& e) override
    {
        lastY = e.position.y;
        dragged = ui.session.settings().masterTune;
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        dragged = juce::jlimit(-100.0, 100.0, dragged + 200.0 * static_cast<double>(lastY - e.position.y) / (e.mods.isShiftDown() ? 2000.0 : 200.0));
        lastY = e.position.y;
        set(dragged);
    }
    void mouseDoubleClick(const juce::MouseEvent&) override { set(0); }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        const float way = wheel.deltaY + wheel.deltaX;
        if (!juce::exactlyEqual(way, 0.0f))
            set(ui.session.settings().masterTune + ((way > 0) != wheel.isReversed ? 1 : -1) * (e.mods.isShiftDown() ? 0.2 : 2.0));
    }
    bool keyPressed(const juce::KeyPress& key) override
    {
        const double now = ui.session.settings().masterTune, step = key.getModifiers().isShiftDown() ? 0.2 : 2.0;
        const int code = key.getKeyCode();
        if (code == juce::KeyPress::upKey || code == juce::KeyPress::rightKey)
            set(now + step);
        else if (code == juce::KeyPress::downKey || code == juce::KeyPress::leftKey)
            set(now - step);
        else if (code == juce::KeyPress::deleteKey)
            set(0);
        else
            return false;
        return true;
    }

protected:
    void draw(juce::Graphics& g) override
    {
        KnobState s;
        static_cast<ControlState&>(s) = state();
        s.isBipolar = true;
        s.position = 0.5 + ui.session.settings().masterTune / 200;
        s.value = text();
        look().knob(g, area(), KnobShape::Beside, area().getHeight(), s);
    }

private:
    float lastY = 0;
    double dragged = 0;
};

void SettingsDialog::addRow(const juce::String& name, const juce::StringArray& values, std::function<int(const Settings&)> chosen,
                            std::function<void(Settings&, int)> choose)
{
    auto row = juce::Rectangle<int>(boxArea.getX() + padding, nextY, boxArea.getWidth() - 2 * padding, 28);
    nextY += 38;
    keep(std::make_unique<Caption>(ui, name, Weight::Regular, ui.theme.valueSize, false)).setBounds(row.removeFromLeft(240));
    Row r;
    r.chosen = std::move(chosen);
    for (int i = 0; i < values.size(); ++i)
    {
        auto& b = keep(std::make_unique<ActionButton>(ui, values[i], [this, choose, i] { ui.session.changeSettings([&](Settings& s) { choose(s, i); }); }));
        b.setAccessibleName(name + ": " + values[i]);
        b.setBounds(row.removeFromLeft(62));
        row.removeFromLeft(4);
        r.buttons.push_back(&b);
    }
    rows.push_back(std::move(r));
}

SettingsDialog::SettingsDialog(Ui& u) : Overlay(u, "Settings")
{
    setBox(620, 466);
    addTitleRow();
    nextY = boxArea.getY() + 64;
    keep(std::make_unique<Caption>(ui, "Master tune", Weight::Regular, ui.theme.valueSize, false)).setBounds(boxArea.getX() + padding, nextY, 240, 40);
    tune = &keep(std::make_unique<TuneKnob>(ui));
    tune->setBounds(boxArea.getX() + padding + 240, nextY, 150, 40);
    nextY += 50;
    addRow("Oversampling", { juce::String::fromUTF8("2\xc3\x97"), juce::String::fromUTF8("4\xc3\x97") }, [](const Settings& s) { return s.oversampling == 4 ? 1 : 0; },
           [](Settings& s, int i) { s.oversampling = i == 1 ? 4 : 2; });
    addRow("Interface scale", { "75 %", "100 %", "125 %", "150 %", "200 %" },
           [](const Settings& s) { return static_cast<int>(std::find(Settings::scales.begin(), Settings::scales.end(), s.scale) - Settings::scales.begin()); },
           [](Settings& s, int i) { s.scale = Settings::scales[static_cast<size_t>(i)]; });
    const auto onOff = [this](const juce::String& name, bool Settings::* member)
    {
        addRow(name, { "On", "Off" }, [member](const Settings& s) { return s.*member ? 0 : 1; }, [member](Settings& s, int i) { s.*member = i == 0; });
    };
    onOff("Animations", &Settings::animations);
    addRow("Velocity curve", { "Soft", "Linear", "Hard" }, [](const Settings& s) { return s.velocityCurve; }, [](Settings& s, int i) { s.velocityCurve = i; });
    onOff("Soft takeover for MIDI controllers", &Settings::softTakeover);
    onOff("Program change selects presets", &Settings::programChange);

    const auto addPath = [this](const juce::String& name, const juce::File& file)
    {
        keep(std::make_unique<Caption>(ui, name, Weight::Regular, ui.theme.valueSize, false)).setBounds(boxArea.getX() + padding, nextY, 110, 24);
        auto& path = keep(std::make_unique<Caption>(ui, file.getFullPathName(), Weight::Regular, ui.theme.labelSize));
        path.setBounds(boxArea.getX() + padding + 110, nextY, boxArea.getWidth() - 2 * padding - 110, 24);
        nextY += 26;
    };
    nextY += 6;
    addPath("User presets", places::presetFolder());
    addPath("Settings file", places::settingsFile());
    keep(std::make_unique<ActionButton>(ui, "Open folder",
                                        [this]
                                        {
                                            const auto folder = places::presetFolder();
                                            if (folder.createDirectory().failed())
                                                ui.showMessage("PolySub cannot write to " + folder.getFullPathName() + ".");
                                            else
                                                folder.revealToUser();
                                        }))
        .setBounds(boxArea.getX() + padding, nextY + 10, 110, 28);
    refresh();
}

void SettingsDialog::refresh()
{
    const auto& s = ui.session.settings();
    for (const auto& row : rows)
        for (size_t i = 0; i < row.buttons.size(); ++i)
            row.buttons[i]->setLit(static_cast<int>(i) == row.chosen(s));
    tune->repaint();
}

// ================================================================================================
// MidiDialog
// ================================================================================================

MidiDialog::MidiDialog(Ui& u) : Overlay(u, "MIDI controllers")
{
    setBox(620, 580);
    addTitleRow();
    auto area = boxArea.reduced(padding).withTrimmedTop(44);
    auto row = area.removeFromTop(28);
    const auto add = [&](const juce::String& text, int width, std::function<void()> does)
    {
        auto& b = keep(std::make_unique<ActionButton>(ui, text, std::move(does)));
        b.setBounds(row.removeFromLeft(width));
        row.removeFromLeft(8);
        return &b;
    };
    learnButton = add(ellipsis("Learn"), 90,
                      [this]
                      {
                          auto& session = ui.session; // closing deletes this object later
                          close();
                          session.learnController(-1);
                      });
    add("Reset to defaults", 130, [this] { ui.session.changeSettings([](Settings& s) { s.ccMap = EngineSettings::defaultCcMap(); }); });
    add("Clear all", 90, [this] { ui.session.changeSettings([](Settings& s) { s.ccMap.fill(-1); }); });
    keep(std::make_unique<Caption>(ui, "Right-click any knob, switch or list to assign a controller. Controllers 1, 4, 11 and 64 have fixed jobs.",
                                   Weight::Regular, ui.theme.labelSize))
        .setBounds(area.removeFromBottom(24));
    area.removeFromTop(10);
    viewport.setBounds(area.removeFromTop(420));
    viewport.setScrollBarsShown(true, false);
    viewport.setWantsKeyboardFocus(false);
    addAndMakeVisible(viewport);
    rebuild();
}

void MidiDialog::rebuild()
{
    const auto& s = ui.session.settings();
    controllers.clear();
    parameters.clear();
    for (int n = 0; n < 128; ++n)
        if (const int p = s.ccMap[static_cast<size_t>(n)]; p >= 0)
        {
            controllers.push_back(n);
            parameters.push_back(p);
        }
    lastValues.clear();
    auto newTable = std::make_unique<juce::Component>();
    std::vector<std::unique_ptr<juce::Component>> newCells;
    constexpr int rowHeight = 30;
    const int width = viewport.getWidth() - 12;
    const auto add = [&](std::unique_ptr<juce::Component> c, int x, int y, int w)
    {
        c->setBounds(x, y + 2, w, rowHeight - 4);
        newTable->addAndMakeVisible(*c);
        newCells.push_back(std::move(c));
    };
    const auto text = [&](const juce::String& t, bool isSecondary)
    { return std::make_unique<Caption>(ui, t, Weight::Regular, ui.theme.valueSize, isSecondary); };
    int y = 0;
    for (size_t i = 0; i < controllers.size(); ++i, y += rowHeight)
    {
        const int cc = controllers[i], p = parameters[i];
        add(text("CC " + juce::String(cc), false), 0, y, 60);
        add(text(toJuce(paramInfo(p).name), false), 60, y, 230);
        add(text(layerOf(p) == 0 ? "Layer A" : (layerOf(p) == 1 ? "Layer B" : "Patch"), true), 290, y, 80);
        auto value = text({}, true);
        lastValues.push_back(value.get());
        add(std::move(value), 370, y, 80);
        auto remove = std::make_unique<ActionButton>(ui, "Remove",
                                                     [this, cc] { ui.session.changeSettings([cc](Settings& c) { c.ccMap[static_cast<size_t>(cc)] = -1; }); });
        remove->setAccessibleName("Remove CC " + juce::String(cc));
        add(std::move(remove), width - 80, y, 80);
    }
    if (controllers.empty())
        add(text("No controllers assigned.", true), 0, y, width);
    newTable->setSize(width, juce::jmax(rowHeight, y));
    // The old rows live on until the call from one of their buttons has returned.
    viewport.setViewedComponent(newTable.get(), false);
    std::swap(table, newTable);
    std::swap(cells, newCells);
    if (newTable != nullptr)
        juce::MessageManager::callAsync([old = std::shared_ptr<juce::Component>(std::move(newTable)),
                                         oldCells = std::make_shared<std::vector<std::unique_ptr<juce::Component>>>(std::move(newCells))] {});
}

void MidiDialog::refresh()
{
    const auto& s = ui.session.settings();
    size_t assigned = 0;
    bool isSame = true;
    for (int n = 0; n < 128; ++n)
        if (const int p = s.ccMap[static_cast<size_t>(n)]; p >= 0)
        {
            isSame = isSame && assigned < controllers.size() && controllers[assigned] == n && parameters[assigned] == p;
            ++assigned;
        }
    if (!isSame || assigned != controllers.size())
        rebuild();
    for (size_t i = 0; i < controllers.size(); ++i)
    {
        const int v = ui.processor.monitor.controllers[static_cast<size_t>(controllers[i])].load(std::memory_order_relaxed);
        lastValues[i]->setText(v < 0 ? juce::String::fromUTF8("\xe2\x80\x94") : juce::String(v));
    }
}

// ================================================================================================
// TuningDialog, AboutDialog
// ================================================================================================

TuningDialog::TuningDialog(Ui& u) : Overlay(u, "Tuning")
{
    setBox(760, 230);
    addTitleRow();
    auto area = boxArea.reduced(padding).withTrimmedTop(48);
    auto knobs = area.removeFromTop(76);
    for (int k = 0; k < 12; ++k)
    {
        constexpr const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        keep(std::make_unique<Knob>(ui, patchParam(pp::scale(k)), names[k])).setBounds(knobs.removeFromLeft(60).reduced(1, 0));
    }
    area.removeFromTop(16);
    auto row = area.removeFromTop(28);
    keep(std::make_unique<ActionButton>(ui, "Reset",
                                        [this]
                                        {
                                            ui.session.beginGesture();
                                            for (int k = 0; k < 12; ++k)
                                                ui.session.change(patchParam(pp::scale(k)), paramInfo(patchParam(pp::scale(k))).defaultPosition);
                                            ui.session.endGesture();
                                        }))
        .setBounds(row.removeFromLeft(80));
    auto& link = keep(std::make_unique<ActionButton>(ui, ellipsis("Settings"),
                                                     [this]
                                                     {
                                                         const auto show = ui.showSettingsDialog;
                                                         close();
                                                         if (show)
                                                             show();
                                                     }));
    link.setBounds(row.removeFromRight(90));
    row.removeFromRight(12);
    masterTune = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Regular, ui.theme.valueSize, true, juce::Justification::centredRight));
    masterTune->setBounds(row.removeFromRight(220));
    refresh();
}

void TuningDialog::refresh()
{
    Overlay::refresh();
    const double cents = ui.session.settings().masterTune;
    masterTune->setText("Master tune " + toJuce(signedText(cents, centsText(std::abs(cents)))));
}

juce::String AboutDialog::text()
{
    return "PolySub's own code: MIT Licence\n"
           "JUCE: JUCE Starter Licence\n"
           "VST3 SDK: MIT Licence\n"
           "LV2 headers: ISC Licence\n"
           "AudioPluginsCore: MIT Licence\n"
           "Barlow Semi Condensed: SIL Open Font License 1.1";
}

AboutDialog::AboutDialog(Ui& u) : Overlay(u, "About PolySub")
{
    setBox(520, 380);
    addTitleRow();
    auto area = boxArea.reduced(padding).withTrimmedTop(44);
    const auto add = [&](const juce::String& words, Weight weight, float size, bool isSecondary, int height)
    { keep(std::make_unique<Caption>(ui, words, weight, size, isSecondary)).setBounds(area.removeFromTop(height)); };
    add("PolySub", Weight::SemiBold, ui.theme.patchNameSize, false, 40);
    add("The One!", Weight::Medium, ui.theme.headingSize, false, 24);
    add("Version " JucePlugin_VersionString ", commit " POLYSUB_COMMIT, Weight::Regular, ui.theme.valueSize, true, 24);
    area.removeFromTop(10);
    juce::StringArray lines;
    lines.addLines(text());
    for (const auto& line : lines)
        add(line, Weight::Regular, ui.theme.valueSize, true, 20);
    area.removeFromTop(10);
    add("PolySub is not affiliated with or endorsed by the makers of the instruments that inspired it. All product names are trademarks of their owners.",
        Weight::Regular, ui.theme.labelSize, true, 44);
}
