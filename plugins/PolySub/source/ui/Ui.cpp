#include "Ui.h"

#include "Controls.h"
#include "Overlays.h"

using namespace polysub;

Ui::Ui(PolySubAudioProcessor& p, juce::Component& c)
    : processor(p), session(p.session()), theme(Theme::standard()), look(std::make_unique<StandardLook>(theme)), canvas(c)
{
}

Ui::~Ui() = default;

// ================================================================================================
// Popups
// ================================================================================================

Overlay& Ui::open(std::unique_ptr<Overlay> overlay)
{
    auto& o = *overlay;
    o.focusBefore = juce::Component::getCurrentlyFocusedComponent();
    overlays.push_back(std::move(overlay));
    canvas.addAndMakeVisible(o);
    o.toFront(false);
    if (o.isShowing())
    {
        auto* first = o.firstFocus();
        (first != nullptr ? first : &o)->grabKeyboardFocus();
    }
    pointed = nullptr;
    return o;
}

void Ui::close(Overlay& overlay)
{
    const auto at = std::find_if(overlays.begin(), overlays.end(), [&](const auto& o) { return o.get() == &overlay; });
    if (at == overlays.end())
        return;
    const auto focus = overlay.focusBefore;
    // Deleted later: this can be a call from one of its own buttons.
    for (auto it = at; it != overlays.end(); ++it)
    {
        canvas.removeChildComponent(it->get());
        closed.push_back(std::move(*it));
    }
    overlays.erase(at, overlays.end());
    pointed = nullptr;
    if (focus != nullptr && focus->isShowing())
        focus->grabKeyboardFocus();
}

void Ui::closeAll()
{
    if (!overlays.empty())
        close(*overlays.front());
}

void Ui::showMenu(juce::Rectangle<int> area, std::vector<MenuItem> items, const juce::String& title)
{
    open(std::make_unique<MenuList>(*this, area, std::move(items), title));
}

void Ui::showMessage(const juce::String& text) { open(std::make_unique<MessageBox>(*this, text, juce::String(), nullptr)); }

void Ui::ask(const juce::String& text, const juce::String& button, std::function<void()> action)
{
    open(std::make_unique<MessageBox>(*this, text, button, std::move(action)));
}

void Ui::showControlMenu(ParamControl& control)
{
    const int index = control.index();
    const auto& info = paramInfo(index);
    const juce::Component::SafePointer<ParamControl> safe(&control);
    std::vector<MenuItem> items;
    items.push_back({ toJuce(info.name), nullptr, false, true });
    items.push_back({ juce::String::fromUTF8("Enter value\xe2\x80\xa6"),
                      [this, safe]
                      {
                          if (safe != nullptr)
                              enterValue(*safe);
                      } });
    items.push_back({ "Reset to default", [this, index] { session.change(index, paramInfo(index).defaultPosition); } });
    items.push_back({ "Learn MIDI CC", [this, index] { session.learnController(index); } });
    if (const int cc = session.settings().controllerOf(index); cc >= 0)
        items.push_back({ "Remove CC " + juce::String(cc),
                          [this, cc] { session.changeSettings([cc](Settings& s) { s.ccMap[static_cast<size_t>(cc)] = -1; }); } });
    if (info.curveParam >= 0)
        items.push_back({ juce::String::fromUTF8("Depth curve\xe2\x80\xa6"), [this, index] { openCurveDialog(index); } });
    if (isLayerParam(index))
    {
        items.push_back({ "Copy to other layer", [this, index] { session.copyToOtherLayer(index); } });
        if (const int destination = destinationOfParam(localOf(index)); destination != DstNone)
            items.push_back({ juce::String::fromUTF8("Add modulation\xe2\x80\xa6"), [this, destination] { addModulation(destination); } });
    }
    showMenu(canvas.getLocalArea(&control, control.getLocalBounds()), std::move(items), toJuce(info.name));
}

void Ui::enterValue(ParamControl& control) { open(std::make_unique<ValueEntry>(*this, control)); }
void Ui::openCurveDialog(int depthParameter) { open(std::make_unique<CurveDialog>(*this, depthParameter)); }

void Ui::openCharacterChooser(int local, const juce::String& stage)
{
    open(std::make_unique<CharacterChooser>(*this, local, stage));
}

// ================================================================================================
// Presets
// ================================================================================================

void Ui::showResult(PresetResult result, const juce::String& fileName)
{
    if (result == PresetResult::NotAPreset)
        showMessage(fileName + " is not a PolySub preset.");
    else if (result == PresetResult::Newer)
        showMessage(fileName + " was saved by a newer version of PolySub and cannot be loaded.");
}

void Ui::loadPreset(const PresetEntry& entry)
{
    const auto fileName = entry.file.getFileName();
    showResult(session.loadPreset(entry), fileName);
}

void Ui::importPreset(const juce::File& file) { showResult(session.importPreset(file), file.getFileName()); }
void Ui::openSaveDialog() { open(std::make_unique<SaveDialog>(*this, nullptr)); }

// ================================================================================================
// Assign mode
// ================================================================================================

void Ui::setAssignSource(int newSource)
{
    source = newSource;
    assignText.clear();
    session.touch();
}

int Ui::findSlot(int slotSource, int destination) const
{
    for (int n = 0; n < numSlots; ++n)
        if (session.choice(at(lp::mx(n, lp::SlotSrc))) == slotSource && session.choice(at(lp::mx(n, lp::SlotDst))) == destination)
            return n;
    return -1;
}

int Ui::findFreeSlot() const
{
    for (int n = 0; n < numSlots; ++n)
        if (session.choice(at(lp::mx(n, lp::SlotSrc))) == SrcNone)
            return n;
    return -1;
}

int Ui::countSlots(int slotSource) const
{
    int count = 0;
    for (int n = 0; n < numSlots; ++n)
        count += session.choice(at(lp::mx(n, lp::SlotSrc))) == slotSource ? 1 : 0;
    return count;
}

void Ui::addModulation(int destination)
{
    const int n = findFreeSlot();
    if (n < 0)
    {
        session.setStatus("All 20 slots are in use.");
        return;
    }
    const int parameter = at(lp::mx(n, lp::SlotDst));
    session.change(parameter, paramInfo(parameter).positionOfIndex(destination));
    if (showView)
        showView(View::Matrix);
    if (showSlot)
        showSlot(n);
}

// ================================================================================================
// Status line
// ================================================================================================

StatusSource* Ui::addressed() const
{
    if (auto* c = dynamic_cast<StatusSource*>(pointed.getComponent()))
        return c;
    auto* focused = juce::Component::getCurrentlyFocusedComponent();
    return focused != nullptr && canvas.isParentOf(focused) ? dynamic_cast<StatusSource*>(focused) : nullptr;
}

Overlay* Ui::top() const { return overlays.empty() ? nullptr : overlays.back().get(); }
void Ui::sweep() { closed.clear(); }
