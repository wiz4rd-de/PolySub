// Undo, presets, settings, learning: the parts behind the interface.

#include "Instance.h"
#include "Json.h"

using namespace polysub;
using namespace polysub::test;

namespace
{
const PresetEntry& entry(Instance& i, const juce::String& name, bool user = false)
{
    const int n = i.session().presets().indexOf(user, name);
    REQUIRE(n >= 0);
    return i.session().presets().all()[static_cast<size_t>(n)];
}
juce::File presetFile(const juce::String& name) { return places::presetFolder().getChildFile(name + ".polysub"); }
} // namespace

TEST_CASE("AC-U7.1 undo and redo over gestures, a preset load and an assignment")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    s.setTexts({ "Mine", "Pad", {}, {} });
    i.set("a.flt.cutoff", 700);
    const auto start = i.positions();
    const auto texts = s.texts();

    i.set("a.flt.cutoff", 900);
    s.beginGesture();
    for (int n = 0; n < 5; ++n)
        i.setPos("a.flt.reso", 0.1 * n);
    s.endGesture();
    i.set("p.volume", -3);
    s.loadPreset(entry(i, "OB Pure"));
    CHECK(s.texts().name == "OB Pure");
    CHECK_FALSE(s.isModified());
    s.beginGesture(); // a matrix assignment is four values and one step
    i.set("a.mx01.src", SrcLfo2);
    i.set("a.mx01.dst", DstCutoff);
    i.set("a.mx01.amt", 0.25);
    s.endGesture();
    const auto end = i.positions();

    for (int n = 0; n < 5; ++n)
        s.undo();
    CHECK(i.positions() == start);
    CHECK(s.texts() == texts);
    CHECK(s.isModified());
    for (int n = 0; n < 5; ++n)
        s.redo();
    CHECK(i.positions() == end);
    CHECK(s.texts().name == "OB Pure");
    CHECK_FALSE(s.canRedo());
    i.run(0.05);
    CHECK(i.processor->engineForTests().position(idOf("a.mx01.amt")) == Approx(0.625));
    CHECK(i.processor->engineForTests().position(idOf("a.osc2.fine")) == Approx(i.pos("a.osc2.fine")));

    // The host's automation is no step.
    while (s.canUndo())
        s.undo();
    i.hostSets("a.flt.reso", 0.9);
    i.play(0.05, { cc(74, 5) });
    CHECK_FALSE(s.canUndo());

    for (int n = 0; n < 101; ++n)
        i.setPos("a.flt.cutoff", 0.2 + 0.001 * n);
    int steps = 0;
    for (; s.canUndo(); ++steps)
        s.undo();
    CHECK(steps == 100);
    CHECK(i.pos("a.flt.cutoff") == Approx(0.2).margin(1e-6));
    i.setPos("a.flt.cutoff", 0.7);
    CHECK_FALSE(s.canRedo());
}

TEST_CASE("AC-U8.1 the modified mark follows every origin of a change")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    const auto reload = [&]
    {
        s.loadPreset(entry(i, "J6 Pure"));
        i.run(0.05);
        REQUIRE_FALSE(s.isModified());
    };
    reload();
    i.set("a.flt.cutoff", 500);
    CHECK(s.isModified());
    reload();
    i.hostSets("a.flt.cutoff", 0.1);
    CHECK(s.isModified());
    reload();
    i.play(0.05, { cc(74, 5) });
    CHECK(s.isModified());
    reload();
    s.setTexts({ "J6 Pure", "Pad", "PolySub", "warm" });
    CHECK(s.isModified());
    CHECK(s.savePreset({ "Saved", "Pad", {}, {} }, false) == Session::SaveResult::Saved);
    CHECK_FALSE(s.isModified());
    CHECK(s.texts().name == "Saved");
}

TEST_CASE("AC-F2.1 loading a preset ends the old sound within 10 ms")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    i.set("a.env2.release", 1);
    i.set("a.dly.on", 1);
    i.play(0.5, { on(60), on(64), on(67) });
    const auto before = i.positions();
    s.loadPreset(entry(i, "J6 Pure"));
    const auto out = i.run(0.5);
    CHECK(out.getMagnitude(0, 0, 240) > 0.001f); // it fades, it does not click off
    CHECK(tmpl_test::isSilent(out, 0, 480 + 32));
    CHECK(s.texts().name == "J6 Pure");
    CHECK(i.processor->monitor.voices == 0); // held keys do not sound until pressed again
    CHECK(i.play(0.2, { off(60), on(60) }).getMagnitude(0, 9600) > 0.01f);
    s.undo();
    CHECK(i.positions() == before);
    CHECK(s.texts().name == "Init");
}

TEST_CASE("AC-F2.2 a preset goes into the selected layer while the key mode plays two")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    const auto isLayerOf = [&](int layer, const juce::String& preset, int presetLayer = 0)
    {
        const auto& p = factoryBank()[static_cast<size_t>(entry(i, preset).factoryIndex)].sound;
        for (int n = 0; n < lp::count; ++n)
            if (n != lp::layerLevel && std::abs(s.position(layerParam(layer, n)) - p.positions[static_cast<size_t>(layerParam(presetLayer, n))]) > 1e-6)
                return false;
        return s.chords()[static_cast<size_t>(layer)] == p.chords[static_cast<size_t>(presetLayer)];
    };

    // One layer: a preset is the whole patch, whichever layer the editor shows.
    s.selectLayer(1);
    CHECK(s.loadTarget() == Session::wholePatch);
    s.loadPreset(entry(i, "OB Pure"));
    CHECK(isLayerOf(0, "OB Pure"));
    CHECK_FALSE(s.isModified());

    // Two layers: only the selected one changes, in one step.
    i.set("p.keyMode", 2);
    i.set("p.split", 50);
    const auto before = i.positions();
    CHECK(s.loadTarget() == 1);
    s.loadPreset(entry(i, "PS Pure"));
    CHECK(isLayerOf(0, "OB Pure"));
    CHECK(isLayerOf(1, "PS Pure"));
    CHECK(s.choice(idOf("p.keyMode")) == 2);
    CHECK(i.value("p.split") == Approx(50));
    CHECK(s.origin().name == "PS Pure");
    CHECK(s.texts().name == "OB Pure");
    CHECK(s.isModified());
    const auto next = s.neighbour(1)->name;
    s.undo();
    CHECK(i.positions() == before);
    CHECK(s.origin().name == "OB Pure");
    s.redo();
    CHECK(s.neighbour(1)->name == next);

    s.selectLayer(0);
    CHECK(s.loadTarget() == 0);
    CHECK(s.origin().name == "OB Pure");
    s.loadPreset(entry(i, "J6 Pure"));
    CHECK(isLayerOf(0, "J6 Pure"));
    CHECK(isLayerOf(1, "PS Pure"));
    CHECK(s.texts().name == "J6 Pure"); // the patch had the name of the preset before
    s.setTexts({ "My split", "Other", {}, {} });
    s.loadPreset(entry(i, "J8 Pure"));
    CHECK(s.texts().name == "My split");
    CHECK(s.origin().name == "J8 Pure");

    s.swapLayers();
    CHECK(s.origin().name == "PS Pure");
    s.selectLayer(1);
    CHECK(s.origin().name == "J8 Pure");

    // Of a preset with two layers the first goes into the layer.
    s.loadPreset(entry(i, "CS Pure"));
    CHECK(isLayerOf(1, "CS Pure"));
    CHECK(isLayerOf(0, "PS Pure"));

    // What a program change loads does not depend on the editor.
    i.play(0.01, { juce::MidiMessage::programChange(1, s.presets().indexOf(false, "CS Pure")) });
    CHECK(isLayerOf(0, "CS Pure"));
    CHECK(isLayerOf(1, "CS Pure", 1));
    CHECK_FALSE(s.isModified());

    // A preset with two layers gives way as a whole with layer A selected, until one of its layers is another sound.
    s.selectLayer(0);
    CHECK(s.loadTarget() == Session::wholePatch);
    s.selectLayer(1);
    CHECK(s.loadTarget() == 1);
    s.loadPreset(entry(i, "OB Pure"));
    s.selectLayer(0);
    CHECK(s.loadTarget() == 0);

    CHECK(s.savePreset({ "Pair", "Pad", {}, {} }, false) == Session::SaveResult::Saved);
    CHECK(s.origin().name == "Pair");
    CHECK(s.loadTarget() == Session::wholePatch);
    s.loadPreset(entry(i, "J6 Pure"));
    CHECK(s.choice(idOf("p.keyMode")) == 0);
    CHECK_FALSE(s.isModified());
}

TEST_CASE("AC-F4.1 start from one synth")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    i.set("a.flt.cutoff", 777);
    s.selectLayer(1);
    const auto before = i.positions();
    s.startFrom(static_cast<int>(Style::P5));
    const auto& p5 = recipe(2).sound.positions;
    for (int n = 0; n < lp::count; ++n)
    {
        const auto a = static_cast<size_t>(layerParam(0, n));
        CHECK(s.position(layerParam(0, n)) == static_cast<double>(before[a]));
        CHECK(s.position(layerParam(1, n)) == Approx(p5[a]).margin(1e-6));
    }
    CHECK(i.value("p.keyMode") == 0);
    CHECK(s.texts().name == "Init");
    CHECK(s.isModified());
    s.undo();
    CHECK(i.positions() == before);

    s.selectLayer(0);
    s.startFrom(static_cast<int>(Style::CS));
    CHECK(i.value("p.keyMode") == 1);
    CHECK(commonStyle(s.values(), 0) == 5);
    CHECK(commonStyle(s.values(), 1) == 5);
    CHECK(i.value("b.layer.detune") == Approx(8).epsilon(1e-4));
    s.startFrom(static_cast<int>(Style::J8));
    CHECK(i.value("p.keyMode") == 0);
    CHECK(commonStyle(s.values(), 0) == 0);
    s.undo();
    s.undo();
    CHECK(i.positions() == before);

    // A style of layer B that is no longer CS: the key mode stays.
    s.startFrom(static_cast<int>(Style::CS));
    i.set("b.lfo5.style", 0);
    s.startFrom(static_cast<int>(Style::J8));
    CHECK(i.value("p.keyMode") == 1);
}

TEST_CASE("AC-F5.2 set all characters of a layer")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    i.set("a.osc2.style", 3);
    i.set("a.env4.style", 7);
    i.set("a.fx1.type", FxP6Phase);
    i.set("a.dly.on", 1);
    i.play(0.2, { on(60) });
    const auto before = i.positions();
    s.setAllStyles(static_cast<int>(Style::CS));
    CHECK(commonStyle(s.values(), 0) == 5);
    const auto e = styleEffects(5);
    CHECK(i.value("a.ring.on") == (e.ring ? 1 : 0));
    CHECK(i.value("a.fx1.type") == e.fx1);
    CHECK(i.value("a.fx2.type") == e.fx2);
    CHECK(i.value("a.dly.on") == 0);
    std::set<int> allowed(styleParams().begin(), styleParams().end());
    allowed.insert({ lp::ringOn, lp::resOn, lp::fx(0, lp::FxType), lp::fx(1, lp::FxType), lp::dlyOn });
    for (int n = 0; n < numParams; ++n)
        if (!allowed.contains(n))
            CHECK(s.position(n) == static_cast<double>(before[static_cast<size_t>(n)]));
    CHECK(i.run(0.2).getMagnitude(0, 9600) > 0.01f);
    CHECK(i.processor->monitor.voices == 1);
    s.undo();
    CHECK(i.positions() == before);
}

TEST_CASE("AC-F11.1 copy, swap and init are one step each")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    i.set("a.flt.cutoff", 300);
    i.set("b.flt.cutoff", 3000);
    s.toggleChordLearning(0);
    s.playKey(60, 100);
    s.playKey(65, 100);
    s.releaseKey(60);
    s.releaseKey(65);
    const auto before = i.positions();
    const auto chords = s.chords();
    REQUIRE(chords[0] == makeChord({ 0, 5 }));

    s.swapLayers();
    for (int n = 0; n < lp::count; ++n)
    {
        CHECK(s.position(layerParam(0, n)) == static_cast<double>(before[static_cast<size_t>(layerParam(1, n))]));
        CHECK(s.position(layerParam(1, n)) == static_cast<double>(before[static_cast<size_t>(layerParam(0, n))]));
    }
    CHECK(s.chords()[1] == chords[0]);
    s.undo();
    CHECK(i.positions() == before);
    CHECK(s.chords() == chords);
    s.copyLayer(0);
    for (int n = 0; n < lp::count; ++n)
        CHECK(s.position(layerParam(1, n)) == s.position(layerParam(0, n)));
    CHECK(s.chords()[1] == chords[0]);
    s.undo();
    CHECK(i.positions() == before);
    s.initPatch();
    for (int n = 0; n < numParams; ++n)
        CHECK(s.position(n) == Approx(paramInfo(n).defaultPosition).margin(1e-6));
    CHECK(s.chords()[0] == Chord {});
    CHECK_FALSE(s.isModified());
    s.undo();
    CHECK(i.positions() == before);
}

TEST_CASE("AC-F10.1 learning a chord")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    s.toggleChordLearning(0);
    CHECK(i.play(0.05, { on(60), on(63), on(67) }).getMagnitude(0, 2400) == 0); // captured, not played
    CHECK(s.isLearningChord());
    i.play(0.05, { off(63), off(60) });
    CHECK(s.isLearningChord());
    i.play(0.05, { off(67) });
    CHECK_FALSE(s.isLearningChord());
    CHECK(s.chords()[0] == makeChord({ 0, 3, 7 }));
    CHECK(i.value("a.voice.chord") == 1);
    i.play(0.05, { on(50) });
    CHECK(i.processor->monitor.voices == 3);
    s.undo();
    CHECK(s.chords()[0] == Chord {});
    CHECK(i.value("a.voice.chord") == 0);

    s.toggleChordLearning(1); // nine keys and one too far
    for (const int k : { 40, 41, 42, 43, 44, 45, 46, 47, 48, 70 })
        s.playKey(k, 90);
    for (const int k : { 40, 41, 42, 43, 44, 45, 46, 47, 48, 70 })
        s.releaseKey(k);
    CHECK(s.chords()[1] == makeChord({ 0, 1, 2, 3, 4, 5, 6, 7 }));
    s.toggleChordLearning(0);
    s.toggleChordLearning(0);
    CHECK_FALSE(s.isLearningChord());
    CHECK_FALSE(i.processor->learningChord);
}

TEST_CASE("AC-F8.1 learning a controller")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    double now = 0;
    s.clock = [&now] { return now; };
    const int pan = idOf("a.amp.pan");
    s.learnController(pan);
    i.play(0.01, { cc(20, 64) });
    CHECK_FALSE(s.isLearning());
    CHECK(s.settings().ccMap[20] == pan);
    CHECK(s.settings().controllerOf(pan) == 20);
    i.play(0.01, { cc(20, 127) });
    CHECK(i.pos("a.amp.pan") == 1);

    const auto before = s.settings();
    s.learnController(pan);
    now += 29999;
    s.update();
    CHECK(s.isLearning());
    now += 2;
    s.update();
    CHECK_FALSE(s.isLearning());
    i.play(0.01, { cc(21, 1) });
    CHECK(s.settings() == before);
}

TEST_CASE("AC-C1.1 reserved controllers cannot be learned")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    const auto before = s.settings();
    s.learnController(idOf("a.amp.pan"));
    for (const int n : { 1, 64, 123 })
    {
        i.play(0.01, { cc(n, 64) });
        CHECK(s.status() == "CC " + juce::String(n) + " is reserved and cannot be assigned.");
        CHECK(s.isLearning());
    }
    CHECK(s.settings() == before);
}

TEST_CASE("AC-C6.1 program change loads presets of the list")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    const auto fourth = s.presets().all()[3].name;
    i.play(0.01, { juce::MidiMessage::programChange(1, 3) });
    CHECK(s.texts().name == fourth);
    i.play(0.01, { juce::MidiMessage::programChange(1, 100) });
    CHECK(s.texts().name == fourth);
    s.changeSettings([](Settings& x) { x.programChange = false; });
    i.play(0.01, { juce::MidiMessage::programChange(1, 0) });
    CHECK(s.texts().name == fourth);
}

TEST_CASE("AC-P3.1 saving under a factory name creates a user preset")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    i.set("a.flt.cutoff", 432);
    CHECK(s.savePreset({ "Init", "Bass", "Me", "x" }, false) == Session::SaveResult::Saved);
    CHECK(presetFile("Init").existsAsFile());
    CHECK(s.presets().all().size() == factoryBank().size() + 1);
    s.loadPreset(entry(i, "Init"));
    CHECK(i.value("a.flt.cutoff") == Approx(paramInfo(idOf("a.flt.cutoff")).valueAt(paramInfo(idOf("a.flt.cutoff")).defaultPosition)).epsilon(1e-4));
    s.loadPreset(entry(i, "Init", true));
    CHECK(i.value("a.flt.cutoff") == Approx(432).epsilon(1e-4));
    CHECK(s.texts().category == "Bass");
}

TEST_CASE("AC-D1.3 texts and chords at their limits survive a preset")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    const auto name = juce::String::repeatedString(juce::String::fromUTF8("\xf0\x9f\x8e\xb9"), 32);
    const PatchTexts t { name, "Effect", juce::String::repeatedString("a", 32), juce::String::repeatedString("c", 200) };
    s.toggleChordLearning(1);
    for (const int k : { 0, 1, 2, 3, 4, 5, 6, 24 })
        s.playKey(30 + k, 90);
    for (const int k : { 0, 1, 2, 3, 4, 5, 6, 24 })
        s.releaseKey(30 + k);
    const auto chords = s.chords();
    REQUIRE(chords[1].size == 8);
    REQUIRE(s.savePreset(t, false) == Session::SaveResult::Saved);
    s.initPatch();
    s.loadPreset(entry(i, name, true));
    CHECK(s.texts() == t);
    CHECK(s.chords() == chords);
    s.setTexts({ juce::String::repeatedString("n", 33), "Pad", {}, {} });
    CHECK(s.texts().name == juce::String::repeatedString("n", 32));
}

TEST_CASE("AC-F3.1 saving over a preset and into a folder that cannot be written")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    REQUIRE(s.savePreset({ "One", "Pad", {}, {} }, false) == Session::SaveResult::Saved);
    const auto old = presetFile("One").loadFileAsString();
    i.set("a.flt.cutoff", 99);
    CHECK(s.savePreset({ "One", "Pad", {}, {} }, false) == Session::SaveResult::Exists);
    CHECK(presetFile("One").loadFileAsString() == old);
    CHECK(s.savePreset({ "One", "Pad", {}, {} }, true) == Session::SaveResult::Saved);
    CHECK(presetFile("One").loadFileAsString() != old);

    places::presetFolder().deleteRecursively(); // the next save makes the folder again
    CHECK(s.savePreset({ "Two", "Pad", {}, {} }, false) == Session::SaveResult::Saved);
    places::presetFolder().deleteRecursively();
    places::presetFolder().replaceWithText("a file where the folder should be");
    i.set("a.flt.cutoff", 98);
    CHECK(s.savePreset({ "Three", "Pad", {}, {} }, false) == Session::SaveResult::Failed);
    CHECK(s.isModified());
}

TEST_CASE("AC-F12.1 rename and delete a user preset")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    s.savePreset({ "One", "Pad", {}, {} }, false);
    s.savePreset({ "Two", "Pad", {}, {} }, false);
    CHECK(s.renamePreset(entry(i, "Two", true), "One", false) == Session::SaveResult::Exists);
    CHECK(s.renamePreset(entry(i, "Two", true), "Three", false) == Session::SaveResult::Saved);
    CHECK_FALSE(presetFile("Two").exists());
    CHECK(presetFile("Three").existsAsFile());
    CHECK(s.presets().indexOf(true, "Three") >= 0);
    CHECK(s.texts().name == "Three");
    CHECK_FALSE(s.isModified());
    CHECK(s.renamePreset(entry(i, "Three", true), "THREE", false) == Session::SaveResult::Saved);
    CHECK(s.presets().indexOf(true, "THREE") >= 0);
    const auto name = s.texts().name;
    s.deletePreset(entry(i, "THREE", true));
    CHECK_FALSE(presetFile("THREE").exists());
    CHECK(s.presets().indexOf(true, "THREE") < 0);
    CHECK(s.texts().name == name);
    CHECK(s.isModified());
    CHECK(s.renamePreset(entry(i, "Init"), "X", false) == Session::SaveResult::Failed);
}

TEST_CASE("AC-F13.1 import and export")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    s.loadPreset(entry(i, "PS Pure"));
    i.set("a.flt.cutoff", 1234.5);
    s.setTexts({ "Out", "Bell", "Me", {} });
    const auto file = folders.root.getChildFile("somewhere.polysub");
    REQUIRE(s.exportPreset(file));
    const auto before = i.positions();
    s.initPatch();
    CHECK(s.importPreset(file) == PresetResult::Loaded);
    CHECK(s.texts().name == "Out");
    for (size_t n = 0; n < before.size(); ++n)
        CHECK(static_cast<double>(i.positions()[n]) == Approx(static_cast<double>(before[n])).margin(1e-6));
    CHECK_FALSE(places::presetFolder().exists());

    const auto rejected = [&](const juce::String& text)
    {
        file.replaceWithText(text);
        const auto result = s.importPreset(file);
        CHECK(s.texts().name == "Out");
        return result;
    };
    CHECK(rejected("") == PresetResult::NotAPreset);
    CHECK(rejected("{}") == PresetResult::NotAPreset);
    CHECK(rejected("{\"format\": \"polysub-patch\", \"version\": 4}") == PresetResult::Newer);
    CHECK(rejected(juce::String(writePreset(Patch())) + juce::String::repeatedString(" ", 1100000)) == PresetResult::NotAPreset);
}

TEST_CASE("AC-P4.1 the settings file")
{
    Folders folders;
    const auto file = places::settingsFile();
    {
        Instance i;
        auto& s = i.session();
        double now = 0;
        s.clock = [&now] { return now; };
        CHECK_FALSE(file.exists());
        s.changeSettings([](Settings& x) { x.masterTune = -7; x.ccMap[30] = 5; });
        now += 900;
        s.update();
        REQUIRE(file.existsAsFile());
        CHECK(Settings::fromJson(file.loadFileAsString().toStdString())->masterTune == -7);
    }
    {
        Instance i;
        CHECK(i.session().settings().masterTune == -7);
        CHECK(i.session().settings().ccMap[30] == 5);
        CHECK_FALSE(i.session().canUndo());
    }
    file.replaceWithText("{ damaged");
    Instance i;
    CHECK(i.session().settings() == Settings());
}

TEST_CASE("AC-P5.1 two thousand user presets")
{
    Folders folders;
    places::presetFolder().createDirectory();
    Patch p;
    for (int n = 0; n < 2001; ++n)
    {
        p.name = "Sound " + std::to_string(10000 + n);
        presetFile(juce::String(p.name)).replaceWithText(juce::String(n == 0 ? writePreset(p) : R"({"format": "polysub-patch", "version": 1, "meta": {"name": ")" + p.name + "\"}}"));
    }
    presetFile("Aa broken").replaceWithText("no");
    Instance i;
    auto& library = i.session().presets();
    CHECK(library.all().size() == factoryBank().size() + 1999); // the broken file is one of the first 2,000
    CHECK(library.isTruncated());
    CHECK(library.unreadable() == juce::StringArray("Aa broken.polysub"));
    size_t found = 0;
    const double took = lowestTime([&](int) { found = library.filter({ "sound 1000", {}, true, true }).size(); }, [&](int) { return found > 0; });
    CHECK(found == 10);
    CHECK(took < speedLimit(100));
}

TEST_CASE("AC-U11.1 characters in the list and the search")
{
    Folders folders;
    Instance i;
    auto& library = i.session().presets();
    CHECK(entry(i, "J6 Pure").characters == "all J6");
    CHECK(entry(i, "CS Pure").characters == "all CS");
    CHECK(entry(i, "Three makers").characters == "J8 J6 OB MM P5");
    CHECK(entry(i, "Juno into OB").characters == "J6 OB CS");
    juce::StringArray found, expected;
    for (const int n : library.filter({ "ob", {}, true, true }))
        found.add(library.all()[static_cast<size_t>(n)].name);
    for (const auto& e : library.all())
        if ((e.name + e.author + e.comment + e.characters).containsIgnoreCase("ob"))
            expected.add(e.name);
    CHECK(found == expected);
    CHECK(found.contains("OB Pure"));
    CHECK(found.contains("Three makers"));
    CHECK(foldText(juce::String::fromUTF8("\xc3\x89T\xc3\x89 \xc5\x81\xc3\xb3" "d\xc5\xba")) == "ete lodz");
    i.session().savePreset({ juce::String::fromUTF8("Caf\xc3\xa9"), "Pad", {}, {} }, false);
    CHECK(library.filter({ "CAFE", {}, true, true }).size() == 1);
    CHECK(library.filter({ {}, "Pad", false, true }).size() == 1);
    const auto& bank = factoryBank();
    CHECK(library.filter({ {}, "Bass", true, true }).size()
          == static_cast<size_t>(std::count_if(bank.begin(), bank.end(), [](const Patch& p) { return p.category == "Bass"; })));
}

TEST_CASE("R-U2 nudges of one control join to one gesture until 500 ms pass")
{
    Folders folders;
    Instance i;
    auto& s = i.session();
    double now = 0;
    s.clock = [&now] { return now; };
    const int reso = idOf("a.flt.reso");
    for (int n = 1; n <= 3; ++n)
    {
        s.nudge(reso, 0.01 * n);
        now += 400;
        s.update();
    }
    CHECK(s.isInGesture());
    now += 200;
    s.update();
    CHECK_FALSE(s.isInGesture());
    s.nudge(reso, 0.5);
    s.undo();
    CHECK(s.position(reso) == Approx(0.03).margin(1e-6));
    s.undo();
    CHECK(s.position(reso) == 0);
}
