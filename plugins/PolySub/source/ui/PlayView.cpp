#include "PlayView.h"

#include "Overlays.h"
#include "Patch.h"
#include "Styles.h"

using namespace polysub;

// ================================================================================================
// Browser
// ================================================================================================

Browser::Browser(Ui& u) : Group(u), list("Sounds", nullptr)
{
    search = &keep(makeTextField(ui, "Search sounds", 100), { 14, 14, 356, 34 });
    search->setTextToShowWhenEmpty("Search name or character, for example CS", ui.theme.textSecondary);
    search->setText(ui.session.display.filter.text, false);
    search->onTextChange = [this]
    {
        ui.session.display.filter.text = search->getText();
        isStale = true;
        refresh();
    };
    search->onReturnKey = [this] { load(0); };

    int x = 14, y = 56;
    const auto addCategory = [&](const juce::String& name, const juce::String& category)
    {
        const auto font = ui.theme.font(Weight::SemiBold, ui.theme.buttonSize);
        const int width = static_cast<int>(juce::GlyphArrangement::getStringWidth(font, name)) + 18;
        if (x + width > 370)
        {
            x = 14;
            y += 30;
        }
        categories.push_back(&button(name, { x, y, width, 26 },
                                     [this, category]
                                     {
                                         ui.session.display.filter.category = category;
                                         isStale = true;
                                         refresh();
                                     }));
        x += width + 5;
    };
    addCategory("All", {});
    for (const auto& c : categoryLabels())
        addCategory(toJuce(c), toJuce(c));
    y += 36;
    const auto addSource = [&](const juce::String& name, int left, bool PresetFilter::* member)
    {
        return &button(name, { left, y, 80, 26 },
                       [this, member]
                       {
                           auto& f = ui.session.display.filter;
                           f.*member = !(f.*member);
                           isStale = true;
                           refresh();
                       });
    };
    factory = addSource("Factory", 14, &PresetFilter::factory);
    user = addSource("User", 100, &PresetFilter::user);
    target = &caption({}, { 192, y, 178, 26 }, true, juce::Justification::centredRight);
    y += 34;

    list.setModel(this);
    list.setBounds(8, y, 368, 550 - y);
    list.setRowHeight(32);
    list.setTitle("Sounds");
    list.setColour(juce::ListBox::backgroundColourId, ui.theme.transparent);
    list.setColour(juce::ListBox::outlineColourId, ui.theme.transparent);
    list.setMultipleSelectionEnabled(false);
    addAndMakeVisible(list);
    empty = &keep(std::make_unique<Caption>(ui, juce::String(), Weight::Regular, ui.theme.valueSize), { 14, y + 8, 356, 40 });
    ui.session.presets().rescan();
}

Browser::~Browser() { list.setModel(nullptr); }

void Browser::focusSearch()
{
    if (search->isShowing())
        search->grabKeyboardFocus();
}

const PresetEntry* Browser::entry(int row)
{
    if (row < 0 || row >= numPresets())
        return nullptr;
    return &ui.session.presets().all()[static_cast<size_t>(rows[static_cast<size_t>(row)])];
}

juce::StringArray Browser::rowTexts(int row)
{
    if (const auto* e = entry(row))
        return { e->name, e->category, e->characters, e->isUser() ? "U" : "F" };
    return { notes[row - numPresets()] };
}

juce::String Browser::emptyText() const
{
    if (!rows.empty())
        return {};
    const auto& f = ui.session.display.filter;
    const auto& all = ui.session.presets().all();
    const bool hasUserPresets = std::any_of(all.begin(), all.end(), [](const PresetEntry& e) { return e.isUser(); });
    return f.user && !f.factory && !hasUserPresets ? "No user presets yet. Save a patch to create one." : "No sound matches. Try another word or category.";
}

juce::String Browser::targetText() const
{
    const auto& s = ui.session;
    if (s.choice(patchParam(pp::keyMode)) == 0)
        return {};
    const int layer = s.loadTarget();
    return layer == Session::wholePatch ? "Replaces both layers" : layer == 0 ? "Loads into layer A" : "Loads into layer B";
}

void Browser::refresh()
{
    auto& s = ui.session;
    const auto& f = s.display.filter;
    target->setText(targetText());
    // The selected layer and the key mode decide which preset counts as the loaded one.
    if (isStale || shownRevision != s.revision() || shownOrigin != s.origin())
    {
        isStale = false;
        shownRevision = s.revision();
        shownOrigin = s.origin();
        auto& library = s.presets();
        rows = library.filter(f);
        notes.clear();
        noteTips.clear();
        if (library.isTruncated())
        {
            notes.add("Showing the first 2,000 presets");
            noteTips.add({});
        }
        if (const auto& bad = library.unreadable(); !bad.isEmpty())
        {
            notes.add(bad.size() == 1 ? juce::String("1 file could not be read") : juce::String(bad.size()) + " files could not be read");
            noteTips.add(bad.joinIntoString("\n"));
        }
        list.updateContent();
        const int loaded = library.indexOf(s.origin().isUser, s.origin().name);
        const auto place = std::find(rows.begin(), rows.end(), loaded);
        if (place != rows.end())
            list.selectRow(static_cast<int>(place - rows.begin()), !list.isShowing(), true);
        else
            list.deselectAllRows();
        empty->setText(emptyText());
        list.repaint();
    }
    if (search->getText() != f.text)
        search->setText(f.text, false);
    for (size_t i = 0; i < categories.size(); ++i)
        categories[i]->setLit(i == 0 ? f.category.isEmpty() : f.category == toJuce(categoryLabels()[i - 1]));
    factory->setLit(f.factory);
    user->setLit(f.user);
    Group::refresh();
}

void Browser::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool isSelected)
{
    const auto& t = ui.theme;
    auto area = juce::Rectangle<int>(width, height).reduced(2, 1);
    const auto* e = entry(row);
    if (e == nullptr)
    {
        if (row - numPresets() >= notes.size())
            return;
        g.setColour(t.textSecondary);
        g.setFont(t.font(Weight::Regular, t.valueSize));
        g.drawText(notes[row - numPresets()], area.reduced(8, 0), juce::Justification::centredLeft, true);
        return;
    }
    const auto& origin = ui.session.origin();
    const bool isLoaded = origin.isUser == e->isUser() && origin.name == e->name;
    if (isLoaded || isSelected)
    {
        g.setColour(isLoaded ? t.accent : t.chip);
        g.fillRoundedRectangle(area.toFloat(), t.controlRadius);
    }
    area.reduce(8, 0);
    const auto text = [&](const juce::String& words, int columnWidth, Weight weight, float size, juce::Colour colour)
    {
        g.setColour(colour);
        g.setFont(t.font(weight, size));
        g.drawText(words, area.removeFromLeft(columnWidth), juce::Justification::centredLeft, true);
        area.removeFromLeft(6);
    };
    const int nameWidth = area.getWidth() - 64 - 104 - 12 - 18;
    text(e->name, nameWidth, Weight::Regular, t.headingSize, t.text);
    const auto second = isLoaded ? t.text : t.textSecondary;
    text(e->category, 64, Weight::Regular, t.valueSize, second);
    text(e->characters, 104, Weight::Regular, t.valueSize, second);
    text(e->isUser() ? "U" : "F", 12, Weight::Regular, t.valueSize, second);
}

juce::String Browser::getTooltipForRow(int row)
{
    if (const auto* e = entry(row))
    {
        const auto font = ui.theme.font(Weight::Regular, ui.theme.headingSize);
        return juce::GlyphArrangement::getStringWidth(font, e->name) > 130 ? e->name : juce::String();
    }
    return noteTips[row - numPresets()];
}

void Browser::load(int row)
{
    if (const auto* e = entry(row))
    {
        const auto copy = *e; // loading can change the list
        ui.loadPreset(copy);
    }
}

void Browser::listBoxItemClicked(int row, const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        showRowMenu(row, ui.canvas.getLocalArea(e.eventComponent, juce::Rectangle<int>(24, 24).withPosition(e.getPosition())));
    else
        load(row);
}

void Browser::showRowMenu(int row, juce::Rectangle<int> area)
{
    const auto* found = entry(row);
    if (found == nullptr || !found->isUser())
        return;
    const auto e = *found;
    std::vector<MenuItem> items;
    items.push_back({ "Rename", [this, e] { ui.open(std::make_unique<SaveDialog>(ui, &e)); } });
    items.push_back({ "Delete", [this, e]
                      { ui.ask("Delete the preset '" + e.name + "'? This cannot be undone.", "Delete", [this, e] { ui.session.deletePreset(e); }); } });
    items.push_back({ "Show file", [e] { e.file.revealToUser(); } });
    ui.showMenu(area, std::move(items), e.name);
}

bool Browser::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress(juce::KeyPress::F10Key, juce::ModifierKeys::shiftModifier, 0) && list.hasKeyboardFocus(true))
    {
        const int row = list.getSelectedRow();
        showRowMenu(row, ui.canvas.getLocalArea(&list, list.getRowPosition(row, true)));
        return true;
    }
    if (key == juce::KeyPress::downKey && search->hasKeyboardFocus(true) && list.isShowing())
    {
        list.grabKeyboardFocus();
        return true;
    }
    return false;
}

// ================================================================================================
// Centre
// ================================================================================================

class PlayView::Centre final : public Group
{
public:
    explicit Centre(Ui& u, PlayView& v) : Group(u), view(v)
    {
        const auto field = [&](const juce::String& title, int length, juce::Rectangle<int> area, juce::String PatchTexts::* member)
        {
            auto& f = keep(makeTextField(ui, title, length), area);
            f.setSelectAllWhenFocused(false);
            const auto commit = [this, &f, member]
            {
                auto texts = ui.session.texts();
                texts.*member = f.getText();
                ui.session.setTexts(texts);
                f.setText(ui.session.texts().*member, false);
            };
            f.onFocusLost = commit;
            f.onReturnKey = commit;
            f.onEscapeKey = [this, &f, member] { f.setText(ui.session.texts().*member, false); };
            fields.push_back({ &f, member });
            return &f;
        };
        auto* name = field("Patch name", maxNameLength, { 20, 14, 448, 46 }, &PatchTexts::name);
        name->setFont(ui.theme.font(Weight::SemiBold, ui.theme.patchNameSize));
        name->applyFontToAllText(ui.theme.font(Weight::SemiBold, ui.theme.patchNameSize));
        name->setColour(juce::TextEditor::backgroundColourId, ui.theme.transparent);
        name->setColour(juce::TextEditor::outlineColourId, ui.theme.transparent);
        name->setIndents(0, 0);
        category = &button("Other", { 20, 66, 110, 28 }, [this] { chooseCategory(); });
        category->setTooltip("Category");
        field("Author", maxAuthorLength, { 136, 66, 332, 28 }, &PatchTexts::author)->setTextToShowWhenEmpty("Author", ui.theme.textSecondary);
        field("Comment", maxCommentLength, { 20, 100, 448, 28 }, &PatchTexts::comment)->setTextToShowWhenEmpty("Comment", ui.theme.textSecondary);
        summary = &keep(std::make_unique<Summary>(ui, view), { 20, 140, 448, 54 });
        constexpr const char* names[] = { "Brightness", "Bite", "Rise", "Tail", "Filter push", "Beating", "Drift", "Effect" };
        for (int m = 0; m < numMacros; ++m)
            keep(std::make_unique<Knob>(ui, patch(pp::macro(m)), names[m], 72.0f, KnobShape::Large), { 20 + 115 * (m % 4), 206 + 124 * (m / 4), 103, 114 });
        heading("Start from one synth", { 20, 462, 300, 24 });
        for (int i = 0; i < numStyles; ++i)
        {
            const int left = 20 + 452 * i / 9;
            auto& b = button(styleTexts(i).label, { left, 494, 20 + 452 * (i + 1) / 9 - 4 - left, 34 }, [this, i] { ui.session.startFrom(i); }, ActionButton::Kind::Synth);
            b.setAccessibleName("Start from " + juce::String(styleTexts(i).reference));
            b.setTooltip(b.getTitle());
        }
    }

    void refresh() override
    {
        for (const auto& [f, member] : fields)
            if (!f->hasKeyboardFocus(true) && f->getText() != ui.session.texts().*member)
                f->setText(ui.session.texts().*member, false);
        category->setText(ui.session.texts().category);
        summary->repaint();
        Group::refresh();
    }

private:
    class Summary final : public Control
    {
    public:
        Summary(Ui& u, PlayView& v) : Control(u), view(v) { setAccessibleName("Open the Sound view"); }
        void mouseUp(const juce::MouseEvent& e) override
        {
            if (getLocalBounds().contains(e.getPosition()))
                ui.showView(View::Sound);
        }
        bool keyPressed(const juce::KeyPress& key) override
        {
            if (key != juce::KeyPress::returnKey && key != juce::KeyPress::spaceKey)
                return false;
            ui.showView(View::Sound);
            return true;
        }
        std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override
        {
            return std::make_unique<juce::AccessibilityHandler>(
                *this, juce::AccessibilityRole::button,
                juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press, [this] { ui.showView(View::Sound); }));
        }

    protected:
        void draw(juce::Graphics& g) override
        {
            const auto& t = ui.theme;
            look().inset(g, area());
            const auto pairs = view.layerSummary();
            auto row = area().reduced(12, 6);
            const float width = row.getWidth() / static_cast<float>(pairs.size());
            for (const auto& [name, value] : pairs)
            {
                auto cell = row.removeFromLeft(width);
                g.setColour(t.textSecondary);
                g.setFont(t.font(Weight::Regular, t.labelSize));
                g.drawText(name, cell.removeFromTop(16), juce::Justification::centredLeft, true);
                g.setColour(t.accentHighlight);
                g.setFont(t.font(Weight::SemiBold, t.valueSize));
                g.drawFittedText(value, cell.toNearestInt(), juce::Justification::centredLeft, 2, 1.0f);
            }
            if (isMouseOver() || showsFocus)
                look().focusRing(g, area());
        }

    private:
        PlayView& view;
    };

    void chooseCategory()
    {
        std::vector<MenuItem> items;
        for (const auto& c : categoryLabels())
            items.push_back({ toJuce(c),
                              [this, c]
                              {
                                  auto texts = ui.session.texts();
                                  texts.category = toJuce(c);
                                  ui.session.setTexts(texts);
                              },
                              ui.session.texts().category == toJuce(c) });
        ui.showMenu(ui.canvas.getLocalArea(category, category->getLocalBounds()), std::move(items), "Category");
    }

    PlayView& view;
    std::vector<std::pair<juce::TextEditor*, juce::String PatchTexts::*>> fields;
    ActionButton* category;
    Summary* summary;
};

// ================================================================================================
// Arpeggiator
// ================================================================================================

class PlayView::ArpColumn final : public Group
{
public:
    explicit ArpColumn(Ui& u) : Group(u)
    {
        const auto isSynced = [this] { return ui.session.choice(patch(pp::arpSync)) != 0; };
        toggle(patch(pp::arpOn), "Arpeggiator", { 16, 14, 130, 30 });
        toggle(patch(pp::arpLatch), "Latch", { 246, 14, 90, 30 });
        multiSwitch(patch(pp::arpMode), "Mode", { 16, 58, 320, 28 }, { "Up", "Down", "Up/Dn ex", "Up/Dn in", "Random" }).setSeparateButtons();
        drawing = &keep(std::make_unique<ArpView>(ui), { 16, 98, 320, 130 });
        note = &caption({}, { 16, 232, 320, 20 });
        caption("Octaves", { 16, 268, 90, 28 });
        multiSwitch(patch(pp::arpRange), "Octaves", { 106, 268, 230, 28 }, { "1", "2", "3", "4" });
        caption("Rate", { 16, 310, 90, 28 });
        multiSwitch(patch(pp::arpSync), "Rate", { 106, 310, 140, 28 }, { "Free", "Synced" });
        selector(patch(pp::arpDiv), "Note value", { 254, 311, 82, 26 }).isEffective = isSynced;
        caption("Plays layer", { 16, 352, 90, 28 });
        multiSwitch(patch(pp::arpTarget), "Plays layer", { 106, 352, 230, 28 });
        const auto wide = [this](int parameter, const juce::String& label, int x) -> Knob& { return wideKnob(parameter, label, x, 420); };
        wide(patch(pp::arpRate), "Speed", 30).isEffective = [isSynced] { return !isSynced(); };
        wide(patch(pp::arpGate), "Gate", 140);
        auto& tempo = wide(patch(pp::tempo), "Tempo", 250);
        const auto fromHost = [this] { return ui.processor.monitor.hasHostTempo.load(std::memory_order_relaxed); };
        tempo.isEffective = [fromHost] { return !fromHost(); };
        tempo.shownValue = [this, fromHost] { return fromHost() ? toJuce(number3(currentTempo(ui))) + " BPM" : juce::String(); };
    }
    void refresh() override
    {
        setAlpha(ui.session.choice(patch(pp::arpOn)) != 0 ? 1.0f : ui.theme.inactiveColumn);
        Group::refresh();
        refreshLive();
    }
    void refreshLive()
    {
        drawing->refresh();
        note->setText(drawing->caption());
    }

private:
    ArpView* drawing;
    Caption* note;
};

// ================================================================================================
// Keyboard
// ================================================================================================

namespace
{
constexpr const char* computerRow = "AWSEDFTGYHUJK";
bool isBlack(int key)
{
    const int k = key % 12;
    return k == 1 || k == 3 || k == 6 || k == 8 || k == 10;
}
int whiteIndex(int key) // white keys below this one, from the lowest C
{
    constexpr int below[] = { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 };
    return 7 * (key / 12 - KeyboardPart::Keys::lowest / 12) + below[key % 12];
}
} // namespace

KeyboardPart::Keys::Keys(Ui& u) : Control(u)
{
    setAccessibleName("Keyboard");
    computerKeys.fill(-1);
}

KeyboardPart::Keys::~Keys()
{
    releaseMouseKey();
    releaseComputerKeys();
}

juce::Rectangle<float> KeyboardPart::Keys::keyArea(int key) const
{
    constexpr float whites = 36;
    const float white = static_cast<float>(getWidth()) / whites, height = static_cast<float>(getHeight());
    const float x = white * static_cast<float>(whiteIndex(key));
    if (!isBlack(key))
        return { x + 1, 0, white - 2, height };
    return { x - 0.3f * white, 0, 0.6f * white, 0.62f * height };
}

int KeyboardPart::Keys::keyAt(juce::Point<float> p) const
{
    int white = -1;
    for (int key = lowest; key <= highest; ++key)
        if (keyArea(key).expanded(isBlack(key) ? 0.0f : 1.0f, 0).contains(p))
        {
            if (isBlack(key))
                return key;
            white = key;
        }
    return white;
}

bool KeyboardPart::Keys::isShownPressed(int key) const
{
    return (shown[static_cast<size_t>(key / 64)] >> (key % 64) & 1u) != 0 || key == mouseKey
           || std::find(computerKeys.begin(), computerKeys.end(), key) != computerKeys.end();
}

void KeyboardPart::Keys::draw(juce::Graphics& g)
{
    const auto& t = ui.theme;
    for (const bool black : { false, true })
        for (int key = lowest; key <= highest; ++key)
        {
            if (isBlack(key) != black)
                continue;
            const auto area = keyArea(key);
            juce::Path p;
            p.addRoundedRectangle(area.getX(), area.getY(), area.getWidth(), area.getHeight(), t.keyRadius, t.keyRadius, false, false, true, true);
            g.setColour(isShownPressed(key) ? t.accentHighlight : (black ? t.blackKey : t.whiteKey));
            g.fillPath(p);
            if (key % 12 == 0)
            {
                g.setColour(t.onHighlight);
                g.setFont(t.font(Weight::Regular, t.labelSize));
                g.drawText(toJuce(noteText(key)), area.withTrimmedTop(area.getHeight() - 20), juce::Justification::centred, false);
            }
        }
    if (showsFocus)
        look().focusRing(g, area());
}

void KeyboardPart::Keys::refreshLive()
{
    std::array<std::uint64_t, 2> now {};
    for (size_t i = 0; i < 2; ++i)
        now[i] = ui.processor.monitor.keys[i].load(std::memory_order_relaxed);
    if (now != shown)
    {
        shown = now;
        repaint();
    }
}

void KeyboardPart::Keys::press(int key, float y)
{
    if (key == mouseKey)
        return;
    releaseMouseKey();
    if (key < 0)
        return;
    mouseKey = key;
    const auto keyHeight = keyArea(key).getHeight();
    ui.session.playKey(key, juce::jlimit(20, 127, juce::roundToInt(20 + 107 * y / keyHeight)));
    repaint();
}

void KeyboardPart::Keys::releaseMouseKey()
{
    if (mouseKey >= 0)
        ui.session.releaseKey(mouseKey);
    mouseKey = -1;
    repaint();
}

void KeyboardPart::Keys::mouseDown(const juce::MouseEvent& e) { press(keyAt(e.position), e.position.y); }
void KeyboardPart::Keys::mouseDrag(const juce::MouseEvent& e) { press(keyAt(e.position), e.position.y); }
void KeyboardPart::Keys::mouseUp(const juce::MouseEvent&) { releaseMouseKey(); }

bool KeyboardPart::Keys::keyPressed(const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown())
        return false;
    const auto letter = juce::CharacterFunctions::toUpperCase(static_cast<juce::juce_wchar>(key.getKeyCode()));
    if (letter == 'Z' || letter == 'X')
    {
        releaseComputerKeys();
        firstNote = juce::jlimit(12, 84, firstNote + (letter == 'Z' ? -12 : 12)); // the row stays inside C0 to C7
        return true;
    }
    const auto place = juce::String(computerRow).indexOfChar(letter);
    if (place < 0)
        return false;
    auto& note = computerKeys[static_cast<size_t>(place)];
    if (note < 0)
    {
        note = firstNote + place;
        ui.session.playKey(note, 100);
        repaint();
    }
    return true;
}

bool KeyboardPart::Keys::keyStateChanged(bool)
{
    bool changed = false;
    for (size_t i = 0; i < computerKeys.size(); ++i)
        if (computerKeys[i] >= 0 && !juce::KeyPress::isKeyCurrentlyDown(computerRow[i]))
        {
            ui.session.releaseKey(computerKeys[i]);
            computerKeys[i] = -1;
            changed = true;
        }
    if (changed)
        repaint();
    return changed;
}

void KeyboardPart::Keys::releaseComputerKeys()
{
    for (auto& note : computerKeys)
        if (note >= 0)
        {
            ui.session.releaseKey(note);
            note = -1;
        }
}

void KeyboardPart::Keys::focusLost(FocusChangeType cause)
{
    releaseComputerKeys();
    Control::focusLost(cause);
}

KeyboardPart::Strip::Strip(Ui& u, bool isBender) : Control(u), isBend(isBender), position(isBender ? 0.5 : u.session.display.modWheel)
{
    setAccessibleName(isBend ? "Pitch bend" : "Mod wheel");
    setTooltip(getTitle());
}

juce::String KeyboardPart::Strip::statusText() const
{
    return getTitle() + " " + toJuce(isBend ? signedText(2 * position - 1, number3(std::abs(200 * position - 100))) : number3(100 * position)) + " %";
}

void KeyboardPart::Strip::set(double x)
{
    x = juce::jlimit(0.0, 1.0, x);
    if (juce::exactlyEqual(x, position))
        return;
    position = x;
    if (isBend)
        ui.processor.postKeyboard(Event::Kind::PitchBend, juce::jmin(16383, juce::roundToInt(16384 * x)));
    else
    {
        ui.session.display.modWheel = x;
        ui.processor.postKeyboard(Event::Kind::Controller, 1, juce::roundToInt(127 * x));
    }
    repaint();
}

void KeyboardPart::Strip::mouseDrag(const juce::MouseEvent& e)
{
    set(1.0 - static_cast<double>((e.position.y - 6) / static_cast<float>(getHeight() - 12)));
}

void KeyboardPart::Strip::mouseUp(const juce::MouseEvent&)
{
    if (isBend)
        set(0.5);
}

bool KeyboardPart::Strip::keyPressed(const juce::KeyPress& key)
{
    const int code = key.getKeyCode();
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::rightKey)
        set(position + 0.05);
    else if (code == juce::KeyPress::downKey || code == juce::KeyPress::leftKey)
        set(position - 0.05);
    else if (code == juce::KeyPress::deleteKey)
        set(isBend ? 0.5 : 0.0);
    else
        return false;
    return true;
}

void KeyboardPart::Strip::refreshLive()
{
    if (isBend)
        return;
    // A wheel on the MIDI keyboard moves the strip too.
    const int received = ui.processor.monitor.controllers[1].load(std::memory_order_relaxed);
    if (received >= 0 && received != juce::roundToInt(127 * position) && !isMouseButtonDown() && received != lastReceived)
    {
        position = received / 127.0;
        ui.session.display.modWheel = position;
        repaint();
    }
    lastReceived = received;
}

void KeyboardPart::Strip::draw(juce::Graphics& g)
{
    const auto& t = ui.theme;
    look().inset(g, area());
    const auto inner = area().reduced(4, 6);
    const float y = inner.getBottom() - inner.getHeight() * static_cast<float>(position), base = isBend ? inner.getCentreY() : inner.getBottom();
    g.setColour(t.accent);
    g.fillRect(inner.withTop(juce::jmin(y, base)).withBottom(juce::jmax(y, base)));
    g.setColour(t.text);
    g.fillRect(inner.getX(), y - t.thinLine, inner.getWidth(), 2 * t.thinLine);
    if (showsFocus)
        look().focusRing(g, area());
}

KeyboardPart::KeyboardPart(Ui& u) : Group(u, false)
{
    hold = &button("Hold", { 0, 46, 56, 28 }, [this] { ui.processor.holdButton.store(!ui.processor.holdButton.load()); refreshLive(); });
    bend = &keep(std::make_unique<Strip>(ui, true), { 64, 0, 26, 104 });
    mod = &keep(std::make_unique<Strip>(ui, false), { 96, 0, 26, 104 });
    caption("Bend", { 60, 105, 34, 15 }, true, juce::Justification::centred);
    caption("Mod", { 92, 105, 34, 15 }, true, juce::Justification::centred);
    keys = &keep(std::make_unique<Keys>(ui), { 132, 0, 1116, 120 });
}

void KeyboardPart::refreshLive()
{
    keys->refreshLive();
    mod->refreshLive();
    hold->setLit(ui.processor.holdButton.load(std::memory_order_relaxed));
}

// ================================================================================================
// PlayView
// ================================================================================================

PlayView::PlayView(Ui& u) : Group(u, false)
{
    presets = &keep(std::make_unique<Browser>(ui), { 16, 12, 384, 558 });
    centre = &keep(std::make_unique<Centre>(ui, *this), { 412, 12, 488, 558 });
    arp = &keep(std::make_unique<ArpColumn>(ui), { 912, 12, 352, 558 });
    keyboard = &keep(std::make_unique<KeyboardPart>(ui), { 16, 584, 1248, 120 });
}

PlayView::~PlayView() = default;

std::vector<std::pair<juce::String, juce::String>> PlayView::layerSummary() const
{
    auto& s = ui.session;
    const auto style = [&](int local) { return toJuce(styleLabels()[static_cast<size_t>(s.choice(ui.at(local)))]); };
    std::vector<std::pair<juce::String, juce::String>> list;
    for (int n = 0; n < 3; ++n)
        list.emplace_back("Osc " + juce::String(n + 1),
                          s.position(ui.at(lp::osc(n, lp::OscLevel))) > 0 ? style(lp::osc(n, lp::OscStyle)) : juce::String("off"));
    list.emplace_back("Filter", style(lp::fltStyle));
    list.emplace_back("Env 1", style(lp::env(0, lp::EnvStyle)));
    list.emplace_back("Env 2", style(lp::env(1, lp::EnvStyle)));
    list.emplace_back("LFO 1", style(lp::lfo(0, lp::LfoStyle)));
    list.emplace_back("Effect", toJuce(fxTypeLabels()[static_cast<size_t>(s.choice(ui.at(lp::fx(0, lp::FxType))))]));
    return list;
}

void PlayView::refresh()
{
    Group::refresh();
    refreshLive();
}

void PlayView::refreshLive()
{
    keyboard->refreshLive();
    arp->refreshLive();
}
