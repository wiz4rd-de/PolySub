// AC-F: the flows of §6, operated in the real editor.

#include "Screen.h"

#include <set>

using namespace polysub;
using namespace polysub::test;

namespace
{
juce::File presetFile(const juce::String& name) { return places::presetFolder().getChildFile(name + ".polysub"); }

juce::TextEditor& field(Screen& s, const juce::String& name)
{
    auto* f = dynamic_cast<juce::TextEditor*>(&s.named(name));
    REQUIRE(f != nullptr);
    return *f;
}

int rowOf(Screen& s, const juce::String& preset)
{
    auto& browser = s->playView().browser();
    for (int i = 0; i < browser.numPresets(); ++i)
        if (browser.rowTexts(i)[0] == preset)
            return i;
    FAIL("no preset " << preset);
    return -1;
}

/** The middle of a row of the preset list. */
juce::Point<float> row(Screen& s, const juce::String& preset)
{
    auto& list = s->playView().browser().listBox();
    const int i = rowOf(s, preset);
    list.scrollToEnsureRowIsOnscreen(i);
    pump(5);
    return s->content().getLocalPoint(&list, list.getRowPosition(i, true).toFloat().getCentre());
}

/** Everything the player can press, turn or type in, as far as it is on the screen. */
std::vector<juce::Component*> operable(Screen& s)
{
    std::vector<juce::Component*> found;
    for (auto* c : s.all<Control>())
        if (c->getWantsKeyboardFocus() && c->isEnabled())
            found.push_back(c);
    for (auto* c : s.all<juce::TextEditor>())
        found.push_back(c);
    return found;
}
} // namespace

TEST_CASE("AC-F1.1 the first launch")
{
    Folders folders;
    {
        Instance instance;
        Screen s(instance);
        CHECK(s->header().patchName() == "Init");
        CHECK(s.session().layer() == 0);
        CHECK(s->playView().isShowing());
        CHECK_FALSE(s->soundView().isShowing());
        auto& browser = s->playView().browser();
        CHECK(browser.numPresets() == static_cast<int>(factoryBank().size()));
        CHECK(browser.searchField().isEmpty());
        s.press(s.centre(s.named("Keyboard")));
        CHECK(instance.run(0.2).getMagnitude(0, 9600) > 0.01f);
        CHECK(instance.processor->monitor.voices == 1);
        s.release();
        s->showView(View::Sound);
        s->showView(View::Matrix);
        pump(1100);
    }
    CHECK(folders.root.getNumberOfChildFiles(juce::File::findFilesAndDirectories) == 0);
}

TEST_CASE("AC-F2.1 selecting a preset in the browser")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.play(0.3, { on(60), on(64) });
    const auto before = instance.positions();
    s.click(row(s, "CS Pure"));
    CHECK(s->header().patchName() == "CS Pure");
    CHECK(tmpl_test::isSilent(instance.run(0.3), 0, 480 + 32));
    CHECK(instance.processor->monitor.voices == 0);
    s.click("Undo");
    CHECK(instance.positions() == before);
    CHECK(s->header().patchName() == "Init");

    // Previous and Next step through the list and wrap at its ends.
    auto& browser = s->playView().browser();
    s.click(row(s, browser.rowTexts(0)[0]));
    s.click("Previous");
    CHECK(s->header().patchName() == browser.rowTexts(browser.numPresets() - 1)[0]);
    s.click("Next");
    CHECK(s->header().patchName() == browser.rowTexts(0)[0]);

    // With the keyboard: search, go down, Enter.
    s.click(s->header().patchName());
    CHECK(browser.searchField().hasKeyboardFocus(true));
    s.type("zzz");
    CHECK(browser.numPresets() == 0);
    CHECK(browser.emptyText() == "No sound matches. Try another word or category.");
    for (int i = 0; i < 3; ++i)
        s.key(juce::KeyPress::backspaceKey);
    s.type("J6 pure");
    CHECK(browser.numPresets() == 1);
    s.focus(browser.listBox());
    s.key(juce::KeyPress::downKey);
    s.key(juce::KeyPress::returnKey);
    CHECK(s->header().patchName() == "J6 Pure");
    browser.searchField().clear();
    s.settle();
    s.click("Factory"); // the two chips are switches
    CHECK(browser.emptyText() == "No user presets yet. Save a patch to create one.");
}

TEST_CASE("AC-F2.2 the browser says which layer a preset goes into")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    auto& browser = s->playView().browser();
    CHECK(browser.targetText().isEmpty());
    s.click(row(s, "OB Pure"));
    instance.set("p.keyMode", 1);
    s.settle();
    CHECK(browser.targetText() == "Loads into layer A");
    CHECK(s->header().patchName().startsWith("A: OB Pure"));
    s.session().selectLayer(1);
    s.settle();
    CHECK(browser.targetText() == "Loads into layer B");
    s.click(row(s, "PS Pure"));
    CHECK(s->header().patchName().startsWith("B: PS Pure"));
    CHECK(browser.listBox().getSelectedRow() == rowOf(s, "PS Pure"));
    s.session().selectLayer(0);
    s.settle();
    CHECK(s->header().patchName().startsWith("A: OB Pure"));
    CHECK(browser.listBox().getSelectedRow() == rowOf(s, "OB Pure"));
    s.session().initPatch();
    s.settle();
    CHECK(browser.targetText().isEmpty());
    s.click(row(s, "CS Pure"));
    CHECK(browser.targetText() == "Replaces both layers");
    CHECK(s->header().patchName() == "CS Pure");
}

TEST_CASE("AC-F3.1 the Save dialog")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.set("a.flt.cutoff", 500);
    s.settle();
    CHECK(s.named("Patch name").isShowing());
    s.click("Save");
    auto& name = field(s, "Name");
    CHECK(name.hasKeyboardFocus(true));
    name.setText(juce::String(), true);
    s.settle();
    CHECK_FALSE(s.named("Save").isEnabled());
    s.type("Mine");
    CHECK(s.named("Save").isEnabled());
    s.click("Save");
    CHECK(s.popup() == nullptr);
    CHECK(presetFile("Mine").existsAsFile());
    CHECK_FALSE(s.session().isModified());
    CHECK(rowOf(s, "Mine") >= 0);

    const auto old = presetFile("Mine").loadFileAsString();
    instance.set("a.flt.cutoff", 900);
    s.settle();
    s.click("Save");
    s.click("Save");
    CHECK(s.dialog<MessageBox>().message() == "A preset named 'Mine' already exists.");
    s.click("Cancel");
    CHECK(field(s, "Name").getText() == "Mine"); // back in the dialog
    CHECK(presetFile("Mine").loadFileAsString() == old);
    s.click("Save");
    s.click("Replace");
    CHECK(s.popup() == nullptr);
    CHECK(presetFile("Mine").loadFileAsString() != old);

    // A folder that cannot be written: a file stands in its place.
    REQUIRE(places::presetFolder().deleteRecursively());
    REQUIRE(places::presetFolder().replaceWithText("in the way"));
    s.click("Save");
    s.click("Save");
    CHECK(s.dialog<MessageBox>().message()
          == "PolySub cannot write to " + places::presetFolder().getFullPathName() + ". The preset was not saved.");
    s.click("OK");
    CHECK(field(s, "Name").getText() == "Mine");
    s.key(juce::KeyPress::escapeKey);
    CHECK(s.popup() == nullptr);
}

TEST_CASE("AC-F4.1 the buttons of Start from one synth")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    const auto before = instance.positions();
    s.click("B off");
    CHECK(s.session().layer() == 1);
    s.click("Start from Sequential Prophet-5");
    const auto after = instance.positions();
    for (int local = 0; local < lp::count; ++local)
    {
        const auto a = static_cast<size_t>(layerParam(0, local)), b = static_cast<size_t>(layerParam(1, local));
        INFO(paramInfo(static_cast<int>(b)).id);
        CHECK(after[a] == before[a]);
        CHECK(static_cast<double>(after[b]) == Approx(recipe(static_cast<int>(Style::P5)).sound.positions[a]).margin(1e-6));
    }
    CHECK(s->header().patchName() == "Init" + juce::String::fromUTF8(" \xe2\x80\xa2"));
    s.click("Undo");
    CHECK(instance.positions() == before);
    s.click("A");
    s.click("Start from Yamaha CS-80");
    CHECK(instance.value("p.keyMode") == 1);
    CHECK(instance.value("b.flt.style") == static_cast<double>(Style::CS));
    s.click("Start from Roland Jupiter-8");
    CHECK(instance.value("p.keyMode") == 0);
}

TEST_CASE("AC-F5.1 choosing a character while a note is held")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    instance.play(0.3, { on(60) });
    for (const auto* id : { "a.flt.style", "a.osc1.style", "a.env2.style" })
    {
        const auto before = instance.positions();
        s.click(s.component(id));
        s.click(*s.dialog<CharacterChooser>().cardList()[static_cast<size_t>(Style::CS)]);
        CHECK(s.popup() == nullptr);
        CHECK(instance.value(id) == static_cast<double>(Style::CS));
        auto after = instance.positions();
        after[static_cast<size_t>(idOf(id))] = before[static_cast<size_t>(idOf(id))];
        CHECK(after == before);
        const auto out = instance.run(0.2);
        for (int start = 0; start + 960 <= out.getNumSamples(); start += 960)
            CHECK(out.getMagnitude(start, 960) > 0.005f);
    }
    CHECK(instance.processor->monitor.voices == 1);
}

TEST_CASE("AC-F6.1 assigning modulation by dragging")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    auto& cutoff = s.control<Knob>("a.flt.cutoff");
    const double position = instance.pos("a.flt.cutoff");
    instance.forgetSteps();
    s.settle();
    s.click("Modulate with LFO 2");
    CHECK(s.right() == "Drag up or down on a ringed control to set the amount. Escape ends.");
    CHECK(cutoff.hasRing());
    CHECK(s.control<ParamControl>("a.flt.mode").isDimmed());
    s.press(s.centre(cutoff));
    s.dragBy(0, -50);
    CHECK(s.right() == juce::String::fromUTF8("LFO 2 \xe2\x86\x92 Cutoff, +25.0 %"));
    s.release();
    CHECK(instance.value("a.mx01.src") == static_cast<double>(SrcLfo2));
    CHECK(instance.value("a.mx01.dst") == static_cast<double>(DstCutoff));
    CHECK(instance.value("a.mx01.amt") == Approx(0.25).margin(1e-5));
    CHECK(instance.value("a.mx01.curve") == 0);
    CHECK(instance.pos("a.flt.cutoff") == position);
    CHECK(cutoff.numDots() == 1);
    CHECK(cutoff.ringAmount() == Approx(0.25).margin(1e-5));
    s.session().undo(); // one step
    CHECK(instance.value("a.mx01.src") == 0);
    CHECK_FALSE(s.session().canUndo());
    s.session().redo();
    s.settle();

    // The next drag edits the same slot; one that ends at 0 leaves a slot that was there before.
    s.press(s.centre(cutoff));
    s.dragBy(0, -20, juce::ModifierKeys::shiftModifier);
    s.release();
    CHECK(instance.value("a.mx01.amt") == Approx(0.26).margin(1e-5));
    CHECK(instance.value("a.mx02.src") == 0);
    auto& reso = s.component("a.flt.reso");
    s.press(s.centre(reso));
    s.dragBy(0, -40);
    CHECK(instance.value("a.mx02.dst") == static_cast<double>(DstResonance));
    s.dragBy(0, 40);
    s.release();
    CHECK(instance.value("a.mx02.src") == 0);
    CHECK(instance.value("a.mx02.dst") == 0);

    s.key(juce::KeyPress::escapeKey);
    CHECK_FALSE(cutoff.hasRing());
    for (int n = 2; n <= numSlots; ++n)
    {
        const auto slot = "a.mx" + juce::String(n).paddedLeft('0', 2).toStdString();
        instance.set(slot + ".src", SrcEnv3);
        instance.set(slot + ".dst", DstResonance);
    }
    s.settle();
    const auto before = instance.positions();
    s.click("Modulate with LFO 2");
    s.press(s.centre(reso));
    s.dragBy(0, -40);
    CHECK(s.right() == "All 20 slots are in use.");
    s.release();
    CHECK(instance.positions() == before);
}

TEST_CASE("AC-F7.1 editing the matrix")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Matrix);
    s.click(s.component("a.mx03.src"));
    s.pick("Ramp 1");
    s.click(s.component("a.mx03.dst"));
    s.pick("Resonance");
    auto& amount = s.component("a.mx03.amt");
    s.press(s.centre(amount));
    s.dragBy(-30, 0);
    s.release();
    s.click(s.component("a.mx03.curve"));
    s.pick("Quadratic");
    CHECK(sourceLabels()[static_cast<size_t>(instance.value("a.mx03.src"))] == "Ramp 1");
    CHECK(destinationLabels()[static_cast<size_t>(instance.value("a.mx03.dst"))] == "Resonance");
    CHECK(instance.pos("a.mx03.amt") == Approx(0.35).margin(1e-5));
    CHECK(curveLabels()[static_cast<size_t>(instance.value("a.mx03.curve"))] == "Quadratic");
    CHECK(s->matrixView().countText().startsWith("1 of 20"));
    s.click("Clear slot 3");
    for (const auto* id : { "a.mx03.src", "a.mx03.dst", "a.mx03.amt", "a.mx03.curve" })
        CHECK(instance.value(id) == Approx(0).margin(1e-9));
    CHECK(s->matrixView().countText().startsWith("0 of 20"));
}

TEST_CASE("AC-F8.1 learning a controller from the context menu")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    double now = 1000;
    s.session().clock = [&now] { return now; };
    s->showView(View::Sound);
    const auto startLearning = [&]
    {
        s.rightClick(s.component("a.amp.pan"));
        s.pick("Learn MIDI CC");
        CHECK(s.right() == juce::String::fromUTF8("Move a controller\xe2\x80\xa6"));
    };
    const auto map = [&] { return s.session().settings().ccMap; };
    const auto before = map();
    startLearning();
    s.key(juce::KeyPress::escapeKey);
    CHECK_FALSE(s.session().isLearning());
    startLearning();
    now += 30'001;
    s.settle();
    CHECK_FALSE(s.session().isLearning());
    CHECK(map() == before);

    startLearning();
    instance.play(0.05, { cc(20, 64) });
    s.settle();
    CHECK_FALSE(s.session().isLearning());
    CHECK(map()[20] == idOf("a.amp.pan"));
    s->context().showMidiDialog();
    CHECK(s.hasText(s.component("a.amp.pan").getTitle()));
    CHECK(s.named("Remove CC 20").isShowing());
    s.key(juce::KeyPress::escapeKey);
    s.moveTo(s.centre(s.component("a.amp.pan")));
    CHECK(s.left().endsWith(", CC 20"));
    s.rightClick(s.component("a.amp.pan"));
    s.pick("Remove CC 20");
    CHECK(map()[20] == -1);

    instance.play(0.05, { cc(64, 0) });
    startLearning();
    instance.play(0.05, { cc(64, 127) });
    s.settle();
    CHECK(s.right() == "CC 64 is reserved and cannot be assigned.");
}

TEST_CASE("AC-F9.1 changing the curve of a depth fader")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    instance.setPos("a.osc.lfoDepth", 0.5);
    s.settle();
    const auto depth = [&] { return s.control<Knob>("a.osc.lfoDepth").valueText(); };
    CHECK(depth() == "1.50 st");
    auto& button = s.control<CurveButton>("a.osc.lfoCurve");
    CHECK(button.buttonText() == "Curve: Cubic");
    s.click(button);
    auto& dialog = s.dialog<CurveDialog>();
    CHECK(s.hasText("Fader curve: LFO 1 to pitch"));
    CHECK(dialog.line() == "The fader stays at 5.0 of 10. The depth changes.");
    CHECK(s.hasText(dialog.line()));
    const char* names[] = { "Linear", "Soft", "Quadratic", "Cubic" };
    const char* depths[] = { "6.00 st", "4.24 st", "3.00 st", "1.50 st" };
    REQUIRE(dialog.cardList().size() == 4);
    for (int i = 0; i < 4; ++i)
    {
        CHECK(dialog.cardList()[static_cast<size_t>(i)]->getTitle() == names[i]);
        CHECK(dialog.depthText(i) == depths[i]);
    }
    s.click(*dialog.cardList()[2]);
    CHECK(s.popup() == &dialog);
    CHECK(instance.pos("a.osc.lfoDepth") == 0.5);
    CHECK(depth() == "3.00 st");
    CHECK(button.buttonText() == "Curve: Quadratic");
    s.click("Close");
    CHECK(s.popup() == nullptr);

    s.click("Perform");
    s.rightClick(s.component("a.vib.wheel"));
    s.pick(juce::String::fromUTF8("Depth curve\xe2\x80\xa6"));
    s.click(*s.dialog<CurveDialog>().cardList()[0]);
    CHECK(instance.value("a.vib.curve") == 0);
    s.key(juce::KeyPress::escapeKey);
    s.moveTo(s.centre(s.component("a.vib.wheel")));
    CHECK(s.left().endsWith(", linear curve"));
}

TEST_CASE("AC-F10.1 the button Learn chord")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    s.click("Voice");
    auto* learn = dynamic_cast<ActionButton*>(&s.named("Learn chord"));
    REQUIRE(learn != nullptr);
    s.click(*learn);
    CHECK(learn->isLit());
    s.click(*learn);
    CHECK_FALSE(learn->isLit());
    s.click(*learn);
    instance.play(0.05, { on(60), on(63), on(67) });
    s.settle();
    CHECK(learn->isLit());
    instance.play(0.05, { off(60), off(63), off(67) });
    s.settle();
    CHECK_FALSE(learn->isLit());
    CHECK(instance.value("a.voice.chord") == 1);
    const auto& chord = s.session().chords()[0];
    REQUIRE(chord.size == 3);
    CHECK((chord.offsets[0] == 0 && chord.offsets[1] == 3 && chord.offsets[2] == 7));
}

TEST_CASE("AC-F11.1 copy, swap and init in the menu")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.set("a.flt.cutoff", 500);
    instance.set("b.flt.cutoff", 5000);
    const auto choose = [&](const juce::String& entry)
    {
        s->header().showMainMenu();
        s.pick(entry);
    };
    const auto start = instance.positions();
    choose("Swap layers");
    CHECK(instance.value("a.flt.cutoff") == Approx(5000));
    CHECK(instance.value("b.flt.cutoff") == Approx(500));
    s.session().undo();
    CHECK(instance.positions() == start);
    choose("Copy layer A to B");
    for (int local = 0; local < lp::count; ++local)
        CHECK(s.session().position(layerParam(1, local)) == s.session().position(layerParam(0, local)));
    s.session().undo();
    CHECK(instance.positions() == start);
    choose("Init patch");
    CHECK(s.session().texts().name == "Init");
    CHECK(instance.value("a.flt.cutoff") != Approx(500));
    s.session().undo();
    CHECK(instance.positions() == start);
}

TEST_CASE("AC-F12.1 renaming and deleting a user preset")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    CHECK(s.session().savePreset({ "Old name", "Pad", {}, {} }, false) == Session::SaveResult::Saved);
    s.settle();
    s.rightClick(row(s, "J6 Pure"));
    CHECK((s.popup() == nullptr || (!s.menuHas("Rename") && !s.menuHas("Delete"))));
    s->context().closeAll();
    s.settle();
    s.rightClick(row(s, "Old name"));
    s.pick("Rename");
    auto& name = field(s, "Name");
    CHECK(name.getText() == "Old name");
    name.selectAll();
    s.type("New name");
    s.click("Save");
    CHECK(s.popup() == nullptr);
    CHECK_FALSE(presetFile("Old name").existsAsFile());
    CHECK(presetFile("New name").existsAsFile());
    s.rightClick(row(s, "New name"));
    s.pick("Delete");
    CHECK(s.dialog<MessageBox>().message() == "Delete the preset 'New name'? This cannot be undone.");
    s.click("Cancel");
    CHECK(presetFile("New name").existsAsFile());
    s.rightClick(row(s, "New name"));
    s.pick("Delete");
    s.click("Delete");
    CHECK_FALSE(presetFile("New name").existsAsFile());
    CHECK(s->playView().browser().numPresets() == static_cast<int>(factoryBank().size()));
}

TEST_CASE("AC-F13.1 a file dropped on the editor")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s.session().startFrom(static_cast<int>(Style::OB));
    const auto file = folders.root.getChildFile("elsewhere").getChildFile("dropped.polysub");
    REQUIRE(file.getParentDirectory().createDirectory());
    REQUIRE(s.session().exportPreset(file));
    const auto exported = instance.positions();
    s.session().initPatch();
    juce::StringArray files { "/nowhere/picture.png", file.getFullPathName() };
    CHECK(s->isInterestedInFileDrag(files));
    CHECK_FALSE(s->isInterestedInFileDrag({ "/nowhere/picture.png" }));
    s->filesDropped(files, 10, 10);
    s.settle();
    const auto now = instance.positions();
    for (size_t i = 0; i < now.size(); ++i)
        CHECK(std::abs(now[i] - exported[i]) <= 1e-6f);
    CHECK(s.popup() == nullptr);
    CHECK(places::presetFolder().getNumberOfChildFiles(juce::File::findFiles) == 0);
}

TEST_CASE("AC-F14.1 everything works from the keyboard")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    const auto tabThrough = [&](const char* place)
    {
        INFO(place);
        const auto expected = operable(s);
        s.focus(*expected.front());
        std::vector<juce::Component*> order;
        for (size_t i = 0; i < expected.size() + 40; ++i)
        {
            s.key(juce::KeyPress::tabKey);
            auto* c = Screen::focused();
            REQUIRE(c != nullptr);
            if (std::find(order.begin(), order.end(), c) != order.end())
                break;
            order.push_back(c);
        }
        for (auto* c : expected)
        {
            INFO(c->getTitle() << " " << c->getComponentID());
            const bool reached = std::any_of(order.begin(), order.end(), [c](auto* o) { return o == c || c->isParentOf(o); });
            CHECK(reached);
        }
        // The header is one block of the round.
        int changes = 0;
        for (size_t i = 0; i < order.size(); ++i)
            changes += s->header().isParentOf(order[i]) != s->header().isParentOf(order[(i + 1) % order.size()]);
        CHECK(changes == 2);
    };
    const int command = juce::ModifierKeys::commandModifier;
    tabThrough("Play");
    s.key('2', command);
    CHECK(s->soundView().isShowing());
    for (int tab = 0; tab < SoundView::numTabs; ++tab)
        for (int page = 0; page < (tab < 2 ? 3 : 1); ++page)
        {
            s->soundView().showTab(tab);
            s->soundView().showPage(page);
            s.settle();
            tabThrough("Sound");
        }
    s.click("Routing");
    tabThrough("Routing");
    s.key('3', command);
    CHECK(s->matrixView().isShowing());
    tabThrough("Matrix");
    s.key('1', command);
    CHECK(s->playView().isShowing());

    s.key('l', command);
    CHECK(s.session().layer() == 1);
    s.key('l', command);
    CHECK(s.session().layer() == 0);
    instance.set("a.flt.cutoff", 500);
    s.key('z', command);
    CHECK(instance.value("a.flt.cutoff") != Approx(500));
    s.key('z', command | juce::ModifierKeys::shiftModifier);
    CHECK(instance.value("a.flt.cutoff") == Approx(500));
    s.key('s', command);
    CHECK(field(s, "Name").isShowing());
    s.key(juce::KeyPress::escapeKey);
    CHECK(s.popup() == nullptr);

    // A modulation, without the pointer.
    s.key('2', command);
    s.focus(s.component("a.flt.cutoff"));
    s.key(juce::KeyPress::F10Key, juce::ModifierKeys::shiftModifier);
    const auto wanted = juce::String::fromUTF8("Add modulation\xe2\x80\xa6");
    REQUIRE(s.menuHas(wanted));
    const auto chooseByKeys = [&](const juce::String& text)
    {
        int index = 0, at = -1, wantedIndex = -1; // the ticked entry is the first that is highlighted
        for (const auto& item : s.dialog<MenuList>().items())
        {
            if (item.isHeader)
                continue;
            if (item.isTicked)
                at = index;
            if (item.text == text)
                wantedIndex = index;
            ++index;
        }
        REQUIRE(wantedIndex >= 0);
        for (; at < wantedIndex; ++at)
            s.key(juce::KeyPress::downKey);
        for (; at > wantedIndex; --at)
            s.key(juce::KeyPress::upKey);
        s.key(juce::KeyPress::returnKey);
    };
    chooseByKeys(wanted);
    CHECK(s->matrixView().isShowing());
    CHECK(instance.value("a.mx01.dst") == static_cast<double>(DstCutoff));
    REQUIRE(Screen::focused() == &s.component("a.mx01.src"));
    s.key(juce::KeyPress::returnKey);
    chooseByKeys("LFO 2");
    CHECK(instance.value("a.mx01.src") == static_cast<double>(SrcLfo2));
    s.focus(s.component("a.mx01.amt"));
    for (int i = 0; i < 3; ++i)
        s.key(juce::KeyPress::pageUpKey);
    CHECK(instance.pos("a.mx01.amt") == Approx(0.8).margin(1e-5));
}

TEST_CASE("AC-P1.1 the messages about files that cannot be loaded")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    REQUIRE(folders.root.createDirectory());
    instance.set("a.flt.cutoff", 500);
    s.settle();
    const auto before = instance.positions();
    const auto drop = [&](const juce::String& name, const juce::String& content)
    {
        const auto file = folders.root.getChildFile(name);
        REQUIRE(file.replaceWithText(content));
        s->filesDropped({ file.getFullPathName() }, 10, 10);
        s.settle();
        const auto message = s.dialog<MessageBox>().message();
        s.click("OK");
        CHECK(s.popup() == nullptr);
        CHECK(instance.positions() == before);
        return message;
    };
    CHECK(drop("bad.polysub", "{ \"format\": ") == "bad.polysub is not a PolySub preset.");
    CHECK(drop("other.polysub", R"({"format": "other", "version": 1})") == "other.polysub is not a PolySub preset.");
    CHECK(drop("empty.polysub", {}) == "empty.polysub is not a PolySub preset.");
    CHECK(drop("big.polysub", juce::String::repeatedString(" ", 1'100'000)) == "big.polysub is not a PolySub preset.");
    CHECK(drop("new.polysub", R"({"format": "polysub-patch", "version": 4})")
          == "new.polysub was saved by a newer version of PolySub and cannot be loaded.");
}

TEST_CASE("AC-P5.1 the browser with more than two thousand user presets")
{
    Folders folders;
    {
        Instance instance;
        CHECK(instance.session().savePreset({ "User 0000", "Pad", {}, {} }, false) == Session::SaveResult::Saved);
    }
    const auto text = presetFile("User 0000").loadFileAsString();
    for (int i = 1; i <= 2000; ++i)
    {
        const auto name = "User " + juce::String(i).paddedLeft('0', 4);
        REQUIRE(presetFile(name).replaceWithText(text.replace("User 0000", name)));
    }
    Instance instance;
    Screen s(instance);
    auto& browser = s->playView().browser();
    s.click("Factory");
    CHECK(browser.numPresets() == 2000);
    CHECK(browser.rowTexts(2000)[0].contains("2,000")); // the notice below them
    s.click(browser.searchField());
    // Each keystroke makes the list shorter: 1, 11, 111.
    const int all = browser.numPresets();
    const double took = lowestTime([&](int) { s.type("1"); }, [&](int) { return browser.numPresets() < all; });
    CHECK(browser.numPresets() > 0);
    CHECK(browser.numPresets() < 30);
    INFO(took << " ms");
    CHECK(took < speedLimit(100));
}

TEST_CASE("Notes from the on-screen keyboard")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    auto& keys = static_cast<KeyboardPart::Keys&>(s.named("Keyboard"));
    const auto keyPoint = [&](int note, float height)
    {
        const auto a = keys.keyArea(note);
        return s->content().getLocalPoint(&keys, juce::Point<float>(a.getCentreX(), a.getY() + height * a.getHeight()));
    };
    s.press(keyPoint(60, 0.95f));
    instance.run(0.1);
    CHECK(instance.processor->monitor.voices == 1);
    s.release();
    instance.run(0.5);
    CHECK(instance.processor->monitor.voices == 0);
    s.focus(keys);
    s.type("a");
    instance.run(0.1);
    CHECK(instance.processor->monitor.voices == 1);
}
