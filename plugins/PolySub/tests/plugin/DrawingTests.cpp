// AC-U9, AC-U10, AC-U11 and AC-F15.1: the character chooser and the drawings.

#include "Screen.h"

#include <random>
#include <set>

using namespace polysub;
using namespace polysub::test;
using Shape = graphs::EnvelopeShape;

namespace
{
/** A drawing with handles, by its place on the current page. */
template <typename View>
struct Handles
{
    Handles(Screen& screen, View& drawing) : s(screen), view(drawing) {}
    juce::Point<float> at(int h) { return s->content().getLocalPoint(&view, view.handlePosition(h).toFloat()); }
    void press(int h) { s.press(at(h)); }
    Screen& s;
    View& view;
};

std::set<int> changedPositions(Instance& instance, const std::vector<float>& before)
{
    std::set<int> changed;
    const auto after = instance.positions();
    for (size_t i = 0; i < after.size(); ++i)
        if (!juce::exactlyEqual(after[i], before[i]))
            changed.insert(static_cast<int>(i));
    return changed;
}

std::set<int> ids(std::initializer_list<const char*> names)
{
    std::set<int> found;
    for (const auto* name : names)
        found.insert(idOf(name));
    return found;
}

void showPage(Screen& s, const char* tab, int page)
{
    s->showView(View::Sound);
    s.click(tab);
    s->soundView().showPage(page);
    s.settle();
}
} // namespace

TEST_CASE("AC-U9.1 the character chooser of each stage")
{
    struct Row
    {
        const char *label, *reference, *sentences[4], *filterFact, *oscillatorFact;
    };
    const Row table[] = {
        { "J8", "Roland Jupiter-8", { "Stable VCOs with a little drift", "Rings but never howls, 4-pole with a 2-pole tap", "Fast and snappy", "Slow to fast, long delay" }, "Never self-oscillates", "Drift \xc2\xb1" },
        { "J6", "Roland Juno-6/60", { "Perfectly stable DCO, sub locked to the oscillator", "4-pole, self-oscillates cleanly", "Soft slider law", "Musical range, short delay" }, "Self-oscillates near the top", "Drift none" },
        { "P5", "Sequential Prophet-5", { "Lively VCOs", "4-pole, thins the bass as resonance rises", "Very wide time range", "Slow to fast" }, "Self-oscillates from 70 %", "Drift \xc2\xb1" },
        { "OB", "Oberheim OB-Xa", { "Loosely tuned VCOs, wide and fat", "2-pole that gets louder with resonance, or 4-pole", "Punchy", "Slow to fast" }, "4-pole oscillates from 93 %", "Drift \xc2\xb1" },
        { "M12", "Oberheim Matrix-12", { "Auto-tuned VCOs, nearly perfect pitch", "4-pole core with all 15 modes, clean", "Computed, with a straight attack", "Computed, very even" }, "8 modes oscillate at the very top", "Drift \xc2\xb1" },
        { "CS", "Yamaha CS-80", { "Individually tuned voices, clearly uneven", "Gentle 2-pole, resonance never takes over", "Short attacks, long decays", "Fast, reaches a growl" }, "Never self-oscillates", "Drift \xc2\xb1" },
        { "MM", "Moog Memorymoog", { "Drifting VCOs, strong low end", "Ladder, saturates when driven", "Slow and heavy when you want it", "Reaches the audio range" }, "Self-oscillates from 80 %", "Drift \xc2\xb1" },
        { "P6", "Korg Polysix", { "Steady VCO, pulse can close completely", "Bright 4-pole, self-oscillates", "Even time range", "Very slow to fast, longest delay" }, "Self-oscillates from 78 %", "Drift \xc2\xb1" },
        { "PS", "Korg PS-3300", { "Divider oscillators, octaves locked in phase", "2-pole with a rough peak, no self-oscillation", "Slow and organ-like", "Reaches the audio range" }, "Never self-oscillates", "Drift \xc2\xb1" },
    };
    Folders folders;
    Instance instance;
    Screen s(instance);
    const auto before = instance.positions();
    struct Stage
    {
        juce::String name;
        int kind, page;
        const char* tab;
        std::string id;
    };
    std::vector<Stage> stages { { "Filter", 1, 0, "Envelopes", "a.flt.style" } };
    for (int n = 1; n <= 3; ++n)
        stages.push_back({ "Osc " + juce::String(n), 0, 0, "Envelopes", "a.osc" + std::to_string(n) + ".style" });
    for (int n = 1; n <= 5; ++n)
    {
        stages.push_back({ "Env " + juce::String(n), 2, (n - 1) / 2, "Envelopes", "a.env" + std::to_string(n) + ".style" });
        stages.push_back({ "LFO " + juce::String(n), 3, (n - 1) / 2, "LFOs", "a.lfo" + std::to_string(n) + ".style" });
    }
    REQUIRE(stages.size() == 14);
    for (const auto& stage : stages)
    {
        INFO(stage.name);
        showPage(s, stage.tab, stage.page);
        auto& selector = s.component(stage.id);
        CHECK(selector.getTitle() == stage.name + " character: J8, in the style of the Roland Jupiter-8");
        s.click(selector);
        auto& chooser = s.dialog<CharacterChooser>();
        CHECK(chooser.title() == stage.name + " character");
        CHECK(s.hasText(chooser.title()));
        CHECK(s.hasText("A character changes how this block behaves. All control positions stay as they are."));
        REQUIRE(chooser.cardList().size() == 9);
        juce::Point<int> last(-1, -1);
        for (size_t i = 0; i < 9; ++i)
        {
            auto& card = *chooser.cardList()[i];
            const auto& row = table[i];
            INFO(row.label);
            CHECK(card.isShowing());
            const auto place = s.areaOf(card).getPosition();
            CHECK((place.y > last.y || (place.y == last.y && place.x > last.x))); // reading order
            last = place;
            CHECK(juce::String(styleTexts(card.style).label) == row.label);
            CHECK(juce::String(styleTexts(card.style).reference) == row.reference);
            CHECK(card.getTitle().contains(row.label));
            CHECK(card.getTitle().contains(row.reference));
            CHECK(card.sentence() == row.sentences[stage.kind]);
            CHECK(card.hasDrawing() == (stage.kind != 0));
            if (stage.kind != 0)
                CHECK(card.drawing({ 0, 0, 200, 60 }).getBounds().getWidth() > 40);
            if (stage.kind == 0)
                CHECK(card.facts().startsWith(juce::String::fromUTF8(row.oscillatorFact)));
            else if (stage.kind == 1)
                CHECK(card.facts() == row.filterFact);
            else if (stage.kind == 2)
                CHECK(card.facts().startsWith("Attack to "));
            else
                CHECK((card.facts().contains(" to ") && card.facts().contains(", here ")));
        }
        switch (juce::roundToInt(stages.size() + static_cast<size_t>(stage.page) + static_cast<size_t>(stage.kind)) % 3)
        {
            case 0: s.key(juce::KeyPress::escapeKey); break;
            case 1: s.click("Close"); break;
            default: s.click(juce::Point<float>(5, 400)); break;
        }
        CHECK(s.popup() == nullptr);
    }
    CHECK(instance.positions() == before);
    CHECK_FALSE(s.session().canUndo());
}

TEST_CASE("AC-U9.2 the cards compute with the positions of the layer")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.setPos("a.env1.attack", 0.5);
    instance.setPos("a.flt.reso", 0.6);
    instance.setPos("a.hpf.cutoff", 0.3);
    s->showView(View::Sound);
    s.settle();
    s.click(s.component("a.env1.style"));
    const auto facts = [&](Style style) { return s.dialog<CharacterChooser>().cardList()[static_cast<size_t>(style)]->facts(); };
    CHECK(facts(Style::J8) == "Attack to 6.00 s, here 77.5 ms");
    CHECK(facts(Style::CS) == "Attack to 1.00 s, here 31.6 ms");
    s.key(juce::KeyPress::escapeKey);

    s.click(s.component("a.flt.style"));
    std::vector<juce::Path> onCards;
    const auto plot = s.all<FilterView>().front()->plot();
    const juce::Rectangle<float> size(0, 0, plot.getWidth(), static_cast<float>(s.all<FilterView>().front()->getHeight()));
    for (auto* card : s.dialog<CharacterChooser>().cardList())
        onCards.push_back(card->drawing(size));
    s.key(juce::KeyPress::escapeKey);
    for (int style = 0; style < numStyles; ++style)
    {
        INFO(styleTexts(style).label);
        instance.set("a.flt.style", style);
        // What the display draws for this style.
        const auto shown = graphs::response(s.session().values(), 0, style, size.getWidth(), size.getHeight());
        CHECK(onCards[static_cast<size_t>(style)].toString() == shown.toString());
        CHECK_FALSE(shown.getBounds().isEmpty());
    }
}

TEST_CASE("AC-U10.1 dragging the peak of an envelope")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.setPos("a.env2.attack", 0.5);
    showPage(s, "Envelopes", 0);
    Handles<EnvelopeView> view(s, *s.all<EnvelopeView>().at(1));
    const auto before = instance.positions();
    const auto attackShown = s.control<Knob>("a.env2.attack").valueText();
    const auto peakShown = s.control<Knob>("a.env2.amp").valueText();
    instance.forgetSteps();
    s.settle();
    GestureLog log(*instance.processor);

    view.press(Shape::Peak);
    s.release();
    CHECK(instance.positions() == before);
    CHECK_FALSE(s.session().canUndo());
    CHECK(log.begins.empty());

    view.press(Shape::Peak);
    s.dragBy(-20, 10);
    CHECK(log.ends.empty());
    s.release();
    CHECK(changedPositions(instance, before) == ids({ "a.env2.attack", "a.env2.amp" }));
    CHECK(instance.pos("a.env2.attack") < 0.5);
    CHECK(instance.pos("a.env2.amp") < 1);
    CHECK(s.control<Knob>("a.env2.attack").valueText() != attackShown);
    CHECK(s.control<Knob>("a.env2.amp").valueText() != peakShown);
    const std::map<int, int> once { { idOf("a.env2.attack"), 1 }, { idOf("a.env2.amp"), 1 } };
    CHECK(log.begins == once);
    CHECK(log.ends == once);
    s.session().undo();
    CHECK(instance.positions() == before);
    CHECK_FALSE(s.session().canUndo());
}

TEST_CASE("AC-U10.2 dragging the corner of an envelope")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.setPos("a.env1.attack", 0.8);
    instance.setPos("a.env1.decay", 0.55);
    instance.setPos("a.env1.release", 0.8);
    showPage(s, "Envelopes", 0);
    Handles<EnvelopeView> view(s, *s.all<EnvelopeView>().front());
    const auto width = view.view.getWidth();
    CHECK_FALSE(view.view.limitLine().has_value());
    view.press(Shape::Corner);
    const auto peak = view.view.handlePosition(Shape::Peak);
    s.dragBy(15, 0);
    CHECK(view.view.handlePosition(Shape::Peak).getDistanceFrom(peak) < 1e-9);
    CHECK(view.view.limitText() == "J8 limit");
    const double limit = view.view.shape().limit(Shape::Corner);
    INFO("limit at " << limit << " of " << width);
    REQUIRE(limit < width);
    REQUIRE(view.view.limitLine().has_value());
    CHECK(*view.view.limitLine() == Approx(limit));
    s.dragTo({ s.areaOf(view.view).toFloat().getRight() + 300, s.pointer.y });
    CHECK(instance.pos("a.env1.decay") == 1.0);
    CHECK(view.view.handlePosition(Shape::Corner).x == Approx(limit).margin(0.01)); // the line stands where the segment ends
    CHECK(view.view.handlePosition(Shape::Peak).getDistanceFrom(peak) < 1e-9);
    s.release();
    CHECK_FALSE(view.view.limitLine().has_value());
    for (int h = 0; h < Shape::numHandles; ++h)
        CHECK(view.view.handlePosition(h).x <= width);
    CHECK(view.view.shape().line().getBounds().getRight() <= static_cast<float>(width) + 0.5f);
}

TEST_CASE("AC-U10.3 every handle goes and comes back")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    showPage(s, "Envelopes", 0);
    Handles<EnvelopeView> view(s, *s.all<EnvelopeView>().front());
    std::mt19937 random(7);
    std::uniform_real_distribution<double> any(0, 1);
    const char* moving[] = { "delay", "attack", "decay", "sustain", "release", "amp", "init" };
    for (int style = 0; style < numStyles; ++style)
    {
        instance.set("a.env1.style", style);
        for (int round = 0; round < 6; ++round)
        {
            for (const auto* name : moving)
                instance.setPos(std::string("a.env1.") + name, std::string(name) == "amp" ? 0.2 + 0.8 * any(random) : any(random));
            s.settle();
            for (int h = 0; h < Shape::numHandles; ++h)
            {
                const auto before = instance.positions();
                view.press(h);
                const int grabbed = view.view.draggedHandle(); // the nearest one, when two are close together
                REQUIRE(grabbed >= 0);
                s.dragBy(15, -8);
                s.dragBy(-15, 8);
                s.release();
                const auto after = instance.positions();
                double worst = 0;
                for (size_t i = 0; i < after.size(); ++i)
                    worst = std::max(worst, std::abs(static_cast<double>(after[i]) - static_cast<double>(before[i])));
                INFO(styleTexts(style).label << ", round " << round << ", handle " << h << " (" << grabbed << ")");
                CHECK(worst <= 0.005);
                for (const auto* name : moving)
                    instance.setPos(std::string("a.env1.") + name, static_cast<double>(before[static_cast<size_t>(idOf(std::string("a.env1.") + name))]));
            }
        }
        const bool isOriginal = style == static_cast<int>(Style::M12) || style == static_cast<int>(Style::CS);
        CHECK(view.view.isHandleFilled(Shape::Start) == isOriginal);
        for (int h : { Shape::Peak, Shape::Corner, Shape::End })
            CHECK(view.view.isHandleFilled(h));
        for (const auto* name : { "delay", "init" })
            instance.setPos(std::string("a.env1.") + name, 0.5);
        for (const auto* name : { "attack", "decay", "sustain", "release", "amp" })
            instance.setPos(std::string("a.env1.") + name, 0.8);
        s.settle();
        s.moveTo(view.at(Shape::Start));
        const auto addition = "(added by PolySub, not on the original " + juce::String(styleTexts(style).label) + ")";
        INFO(s.right());
        CHECK(s.right().endsWith(addition) == !isOriginal);
    }
}

TEST_CASE("AC-U10.4 the handles of the filter display")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    instance.setPos("a.flt.cutoff", 0.8);
    instance.setPos("a.hpf.cutoff", 0.2);
    s.settle();
    Handles<FilterView> view(s, *s.all<FilterView>().front());
    const auto area = s.areaOf(view.view).toFloat();
    auto before = instance.positions();
    view.press(FilterView::Cutoff);
    s.dragTo({ area.getCentreX(), area.getY() - 20 });
    s.release();
    CHECK(instance.pos("a.flt.cutoff") == Approx(0.5).margin(1e-3));
    CHECK(instance.value("a.flt.cutoff") == Approx(632.46).epsilon(0.01));
    CHECK(instance.pos("a.flt.reso") == 1.0);
    CHECK(changedPositions(instance, before) == ids({ "a.flt.cutoff", "a.flt.reso" }));

    before = instance.positions();
    view.press(FilterView::HighPass);
    s.dragBy(30, -40);
    s.release();
    CHECK(changedPositions(instance, before) == ids({ "a.hpf.cutoff" }));
    instance.set("a.hpf.mode", 1);
    s.settle();
    before = instance.positions();
    view.press(FilterView::HighPass);
    s.dragBy(0, -40);
    s.release();
    CHECK(changedPositions(instance, before) == ids({ "a.hpf.reso" }));
    CHECK(instance.pos("a.hpf.reso") > 0.1);
    view.press(FilterView::HighPass);
    s.dragTo({ area.getX() - 10, s.pointer.y });
    s.release();
    CHECK(instance.pos("a.hpf.cutoff") == 0.0);
}

TEST_CASE("AC-U10.5 the points of a tracking drawing")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    s.click("Modifiers");
    auto& point = s.component("a.trk2.p3");
    auto& view = *point.getParentComponent();
    const auto before = instance.positions();
    GestureLog log(*instance.processor);
    s.press(s.centre(point));
    s.dragTo({ s.pointer.x + 12, s.areaOf(view).toFloat().getY() - 30 });
    s.release();
    CHECK(instance.pos("a.trk2.p3") == 1.0);
    CHECK(changedPositions(instance, before) == ids({ "a.trk2.p3" }));
    CHECK(log.begins == std::map<int, int> { { idOf("a.trk2.p3"), 1 } });
    CHECK(log.ends == log.begins);

    instance.setPos("a.trk2.p3", 0.5);
    s.focus(point);
    s.key(juce::KeyPress::upKey);
    CHECK(instance.pos("a.trk2.p3") == Approx(0.51).margin(1e-6));
    s.key(juce::KeyPress::F10Key, juce::ModifierKeys::shiftModifier);
    CHECK(s.menuHas("Reset to default"));
    CHECK(s.menuHas("Learn MIDI CC"));
}

TEST_CASE("AC-U10.6 an envelope with the longest times of M12")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.set("a.env1.style", static_cast<double>(Style::M12));
    showPage(s, "Envelopes", 0);
    Handles<EnvelopeView> view(s, *s.all<EnvelopeView>().front());
    const auto width = view.view.getWidth();

    // A short attack and decay beside the longest release: every handle can still be grabbed on its own.
    instance.set("a.env1.attack", envAttackPosition(4, 0.01));
    instance.set("a.env1.decay", envDecayPosition(4, 0.1));
    instance.setPos("a.env1.release", 1);
    s.settle();
    for (const int h : { Shape::Peak, Shape::Corner, Shape::End })
    {
        view.press(h);
        CHECK(view.view.draggedHandle() == h);
        s.release();
        CHECK(view.view.handlePosition(h).x <= width);
    }
    s.moveTo(view.at(Shape::End));
    INFO(s.right());
    CHECK(s.right().contains("Release 90.0 s"));

    // From the default release the limit stands inside the drawing, and the handle can be dragged there.
    instance.setPos("a.env1.release", 0.3);
    s.settle();
    view.press(Shape::End);
    s.dragBy(15, 0);
    CHECK(view.view.limitText() == "M12 limit");
    REQUIRE(view.view.limitLine().has_value());
    s.dragTo({ s.areaOf(view.view).toFloat().getX() + static_cast<float>(*view.view.limitLine()) + 12, s.pointer.y });
    CHECK(instance.pos("a.env1.release") == 1.0);
    s.release();

    // All times at their ends
    for (const auto* name : { "attack", "decay", "release" })
        instance.setPos(std::string("a.env1.") + name, 1);
    s.settle();
    CHECK(view.view.handlePosition(Shape::End).x <= width);
    s.moveTo(view.at(Shape::Peak));
    CHECK(s.right().contains("Attack 16.0 s"));
    s.moveTo(view.at(Shape::Corner));
    CHECK(s.right().contains("Decay 90.0 s"));
}

TEST_CASE("AC-F15.1 shaping a sound in the filter display")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    instance.setPos("a.flt.cutoff", 0.4);
    instance.setPos("a.flt.reso", 0.3);
    s.settle();
    const auto before = instance.positions();
    instance.forgetSteps();
    s.settle();
    Handles<FilterView> view(s, *s.all<FilterView>().front());
    s.moveTo(view.at(FilterView::Cutoff));
    CHECK(s.right().endsWith(". Drag sideways for cutoff, up for resonance."));
    s.press(s.pointer);
    CHECK(s.right().startsWith("Cutoff "));
    juce::String lastCutoff, lastReso;
    for (int i = 0; i < 3; ++i)
    {
        s.dragBy(20, -10);
        const auto cutoff = s.control<Knob>("a.flt.cutoff").valueText(), reso = s.control<Knob>("a.flt.reso").valueText();
        CHECK(cutoff != lastCutoff);
        CHECK(reso != lastReso);
        CHECK(s.right() == "Cutoff " + cutoff + juce::String::fromUTF8(" \xc2\xb7 ") + "Resonance " + reso);
        lastCutoff = cutoff;
        lastReso = reso;
    }
    s.release();
    CHECK(instance.pos("a.flt.cutoff") > 0.4);
    CHECK(instance.pos("a.flt.reso") > 0.3);
    s.session().undo();
    CHECK(instance.positions() == before);
    CHECK_FALSE(s.session().canUndo());
}

TEST_CASE("AC-U11.2 the text of the Set all row")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    const auto litButtons = [&]
    {
        juce::StringArray lit;
        for (auto* b : s.all<ActionButton>())
            if (b->getTitle().startsWith("Set every stage to ") && b->isLit())
                lit.add(b->getTitle().fromFirstOccurrenceOf(" to ", false, false));
        return lit;
    };
    s.click("Set every stage to Roland Juno-6/60");
    CHECK(s.hasText("Characters: All Juno-6/60"));
    CHECK(litButtons() == juce::StringArray { "Roland Juno-6/60" });
    const auto& style = paramInfo(idOf("a.lfo3.style"));
    const double took = timeToShow([&](int n) { instance.hostSets("a.lfo3.style", style.positionOfIndex(static_cast<int>(n == 1 ? Style::J6 : Style::P5))); },
                                   [&](int n) { return s.hasText(n == 1 ? "Characters: All Juno-6/60" : "Characters: Mixed"); });
    WARN("Shown after " << took << " ms");
    CHECK(took <= speedLimit(50));
    CHECK(litButtons().isEmpty());
}

TEST_CASE("AC-U11.3 the note-order drawing")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.set("p.arp.on", 1);
    instance.set("p.arp.latch", 1);
    s.settle();
    auto& view = *s.all<ArpView>().front();
    CHECK(view.caption().startsWith("Example C E G"));
    instance.play(0.1, { on(60), on(64), on(67) });
    s.settle();
    const auto keys = [&](int mode)
    {
        instance.set("p.arp.mode", mode);
        s.settle();
        std::vector<int> found;
        for (const auto& bar : view.bars())
            found.push_back(bar.key);
        return found;
    };
    const auto& modes = *paramInfo(idOf("p.arp.mode")).labels;
    const auto mode = [&](std::string_view name)
    {
        for (size_t i = 0; i < modes.size(); ++i)
            if (std::string_view(modes[i]) == name)
                return static_cast<int>(i);
        FAIL("no mode " << name);
        return 0;
    };
    CHECK(keys(mode("Up/Down exclusive")) == std::vector<int> { 60, 64, 67, 64, 60, 64, 67, 64 });
    CHECK(view.caption() == "Your keys, 4 steps, then repeats");
    CHECK_FALSE(view.bars()[3].isRepetition);
    CHECK(view.bars()[4].isRepetition);
    CHECK(keys(mode("Up/Down inclusive")).size() == 12);
    CHECK(view.caption() == "Your keys, 6 steps, then repeats");
    keys(mode("Random"));
    CHECK(view.caption().endsWith(", random order"));
    CHECK_FALSE(view.caption().contains("steps"));
}

TEST_CASE("AC-U11.4 the delay time")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    s.click("Effects");
    instance.set("p.tempo", 120);
    instance.set("a.dly.on", 1);
    instance.set("a.dly.sync", 1);
    instance.set("a.dly.note", 1);
    instance.set("a.dly.feel", 2);
    s.settle();
    CHECK(s.hasText("375 ms at 120 BPM"));
}

TEST_CASE("AC-U11.7 the list of filter modes")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    auto& mode = s.control<FilterModeSelector>("a.flt.mode");
    auto& view = *s.all<FilterView>().front();
    const juce::String low12 = "Low-pass 12 dB/oct", low24 = "Low-pass 24 dB/oct", high18 = "High-pass 18 dB/oct";
    /** The entries of the open list, "-" for the divider; the ticked one is checked. */
    const auto list = [&](Style style, const juce::String& ticked)
    {
        instance.set("a.flt.style", static_cast<double>(style));
        s.settle();
        CHECK(mode.valueText() == ticked);
        s.click(mode);
        juce::StringArray entries;
        for (const auto& item : s.dialog<MenuList>().items())
        {
            entries.add(item.isDivider ? "-" : item.text);
            CHECK(item.isTicked == (item.text == ticked));
        }
        s.key(juce::KeyPress::escapeKey);
        return entries;
    };

    auto entries = list(Style::J8, low24);
    CHECK(entries.size() == 16);
    entries.removeRange(4, 12);
    CHECK(entries == juce::StringArray { low12, low24, "-", "Low-pass 6 dB/oct" });
    CHECK(list(Style::J6, low24).indexOf("-") == 1);
    CHECK(list(Style::M12, low24).size() == 15);
    CHECK_FALSE(list(Style::M12, low24).contains("-"));
    CHECK(view.note().isEmpty());

    // A mode that the style lacks is kept, and the closest one plays and shows.
    instance.set("a.flt.mode", ModeHP3);
    CHECK(list(Style::CS, "High-pass 12 dB/oct") == juce::StringArray { low12, "-", "High-pass 12 dB/oct", "Band-pass 6 dB/oct per side", "Notch" });
    CHECK(view.note() == "Closest to " + high18);
    s.moveTo(s.centre(mode));
    CHECK(s.left() == "Filter mode High-pass 12 dB/oct, closest to " + high18);
    CHECK(list(Style::PS, low12) == juce::StringArray { low12 });
    s.focus(mode);
    s.key(juce::KeyPress::downKey); // nothing else to step to
    CHECK(instance.value("a.flt.mode") == static_cast<double>(ModeHP3));
    list(Style::P6, high18);
    CHECK(view.note().isEmpty());

    // The keys start from the mode that plays.
    list(Style::CS, "High-pass 12 dB/oct");
    s.key(juce::KeyPress::downKey);
    CHECK(instance.value("a.flt.mode") == static_cast<double>(ModeBP2));
    CHECK(view.note().isEmpty());
}

TEST_CASE("AC-U11.8 levels in the waveform drawing")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    const std::array<const char*, 4> names { "a.osc1.saw", "a.osc1.pulse", "a.osc1.tri", "a.osc1.sine" };
    const auto height = [&](int style, unsigned waveforms)
    {
        instance.set("a.osc1.style", style);
        for (size_t w = 0; w < names.size(); ++w)
            instance.set(names[w], (waveforms >> w) & 1u);
        return static_cast<double>(graphs::oscillatorWave(s.session().values(), 0, 0, 400, 100).getBounds().getHeight());
    };
    const int m12 = static_cast<int>(Style::M12);
    const double saw = height(m12, 1);
    CHECK(height(m12, 2) / saw == Approx(0.52).margin(0.02));
    CHECK(height(m12, 4) / saw == Approx(1.58).margin(0.03));
    CHECK(height(m12, 4) == Approx(height(0, 4)).margin(0.5));
    const int ob = static_cast<int>(Style::OB);
    CHECK(height(ob, 2) / height(ob, 1) == Approx(0.77).margin(0.02));
    for (int style = 0; style < numStyles; ++style)
        for (unsigned waveforms = 1; waveforms < 16; ++waveforms)
        {
            CAPTURE(style, waveforms);
            CHECK(height(style, waveforms) <= 84.5);
        }
}

TEST_CASE("AC-U3.4 the high-pass is a block of its own with every character")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    CHECK(s.hasText("High-pass"));
    auto* block = s.component("a.hpf.mode").getParentComponent();
    for (const auto* id : { "a.hpf.cutoff", "a.hpf.reso", "a.hpf.link", "a.hpf.j6Step" })
        CHECK(s.component(id).getParentComponent() == block);
    CHECK(s.component("a.flt.envSrc").getParentComponent() != block);
    auto& slope = s.control<MultiSwitch>("a.hpf.mode");
    for (int style = 0; style < numStyles; ++style)
    {
        instance.set("a.flt.style", style);
        s.settle();
        CHECK_FALSE(slope.isDimmed());
        for (const int side : { 1, 0 })
        {
            s.click(s.centre(slope) + juce::Point<float>(side == 1 ? 30.0f : -30.0f, 0));
            CHECK(instance.value("a.hpf.mode") == side);
        }
    }

    // The Juno high-pass changes nothing but itself, and the display shows it.
    auto& juno = s.control<MultiSwitch>("a.hpf.j6Step");
    const auto before = instance.positions();
    const auto response = [&](double hz) { return graphs::responseDb(s.session().values(), 0, 0, hz); };
    const double flat = response(100);
    for (const int step : { 1, 2, 3, 0 })
    {
        s.click((s.areaOf(juno).getPosition() + juno.partArea(step).getCentre()).toFloat());
        CAPTURE(step);
        CHECK(instance.value("a.hpf.j6Step") == step);
        CHECK(changedPositions(instance, before) == (step > 0 ? ids({ "a.hpf.j6Step" }) : ids({})));
        const double cutoff = j6HighpassCutoff(step);
        CHECK(response(100) - flat == Approx(-10 * std::log10(1 + cutoff * cutoff / 1e4)).margin(0.001));
    }
}

TEST_CASE("AC-U11.5 the modulation strip")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    const auto sourceNamed = [&](std::string_view name)
    {
        const auto& names = sourceLabels();
        for (size_t i = 0; i < names.size(); ++i)
            if (std::string_view(names[i]) == name)
                return static_cast<double>(i);
        FAIL("no source " << name);
        return 0.0;
    };
    instance.set("a.mx01.src", sourceNamed("Ramp 2"));
    instance.set("a.mx02.src", sourceNamed("LFO 4"));
    instance.set("a.mx03.src", sourceNamed("LFO 4"));
    s->showView(View::Sound);
    s.settle();
    juce::StringArray names;
    std::map<juce::String, int> counts;
    auto chips = s.all<SourceChip>();
    std::sort(chips.begin(), chips.end(), [&](auto* a, auto* b) { return s.areaOf(*a).getX() < s.areaOf(*b).getX(); });
    for (auto* chip : chips)
    {
        const juce::String name = sourceLabels()[static_cast<size_t>(chip->source())];
        names.add(name);
        counts[name] = chip->count();
    }
    const auto inOrder = names.joinIntoString(", ");
    CHECK((inOrder == "Env 1, Env 2, LFO 1, LFO 2, Velocity, Pressure, Mod wheel, Key, Ramp 2, LFO 4"
           || inOrder == "Env 1, Env 2, LFO 1, LFO 2, Velocity, Pressure, Mod wheel, Key, LFO 4, Ramp 2"));
    CHECK(counts["Ramp 2"] == 1);
    CHECK(counts["LFO 4"] == 2);
    CHECK(counts["Env 1"] == 0);
    s.click("17 more");
    CHECK(s.all<SourceChip>().size() == 10 + 17);
}

TEST_CASE("AC-U11.9 LFO waveforms that only push upwards")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    instance.set("a.lfo1.wave", 4);
    showPage(s, "LFOs", 0);
    auto& view = *s.all<LfoView>().front();
    const auto picture = [&](Style style)
    {
        instance.set("a.lfo1.style", static_cast<int>(style));
        s.settle();
        return view.createComponentSnapshot(view.getLocalBounds());
    };
    const auto isSame = [](const juce::Image& a, const juce::Image& b)
    {
        for (int y = 0; y < a.getHeight(); ++y)
            for (int x = 0; x < a.getWidth(); ++x)
                if (a.getPixelAt(x, y) != b.getPixelAt(x, y))
                    return false;
        return true;
    };
    const auto around = picture(Style::J8);
    CHECK(isSame(around, picture(Style::CS)));
    CHECK_FALSE(isSame(around, picture(Style::OB)));
    CHECK_FALSE(isSame(picture(Style::OB), picture(Style::MM)));
    CHECK(isSame(picture(Style::P5), picture(Style::MM)));

    s.click(s.component("a.lfo1.style"));
    const juce::Rectangle<float> size(0, 0, 230, 64);
    for (int style = 0; style < numStyles; ++style)
    {
        INFO(styleTexts(style).label);
        const auto area = s.dialog<CharacterChooser>().cardList()[static_cast<size_t>(style)]->drawing(size).getBounds();
        const float zero = graphs::lfoZeroLine(style, 4, size.getHeight());
        CHECK(size.contains(area));
        CHECK(area.getY() < zero - 20);
        if (lfoPeak(style, 4) > 0)
            CHECK(std::abs(area.getBottom() - zero) < 0.01f);
        else
            CHECK(area.getBottom() > zero + 20);
    }
    s.key(juce::KeyPress::escapeKey);

    instance.setPos("a.osc.lfoDepth", std::cbrt(0.25));
    instance.setPos("a.flt.lfoDepth", std::sqrt(0.2));
    s->showView(View::Matrix);
    const auto entries = [&](Style style, int wave)
    {
        instance.set("a.lfo1.style", static_cast<int>(style));
        instance.set("a.lfo1.wave", wave);
        s.settle();
        juce::String all;
        for (const auto& e : s.all<MatrixView>().front()->panelEntries())
            all << e.text << "; ";
        return all;
    };
    CHECK(entries(Style::MM, 4).contains("0 to +6.00 st (Cubic)"));
    CHECK(entries(Style::MM, 4).contains("0 to +2.00 oct"));
    for (const auto& text : { entries(Style::J8, 4), entries(Style::MM, 0) })
    {
        CHECK(text.contains(toJuce(plusMinus) + "3.00 st (Cubic)"));
        CHECK(text.contains(toJuce(plusMinus) + "1.00 oct"));
    }
    // The pulse width: only upwards in J8, J6 and P6, whatever the waveform is
    instance.set("a.osc1.pulse", 1);
    instance.set("a.osc1.pwmSrc", 1);
    instance.set("a.osc1.pwmDepth", 0.5);
    instance.set("a.osc1.style", static_cast<int>(Style::J6));
    CHECK(entries(Style::J8, 0).contains("Osc 1 pulse width, 0 to +50.0 %"));
    CHECK(entries(Style::MM, 4).contains("Osc 1 pulse width, 0 to +50.0 %"));
    instance.set("a.osc1.style", static_cast<int>(Style::P5));
    CHECK(entries(Style::J8, 0).contains("Osc 1 pulse width, " + toJuce(plusMinus) + "50.0 %"));
    CHECK(entries(Style::MM, 4).contains("Osc 1 pulse width, 0 to +100 %"));
    instance.set("a.osc1.pwmSrc", 3);
    CHECK(entries(Style::J8, 0).contains("Osc 1 pulse width, 50.0 %"));
}

TEST_CASE("AC-U11.6 the use of an envelope")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    showPage(s, "Envelopes", 0);
    const auto uses = [&](double filter, double amp)
    {
        instance.set("a.flt.envSrc", filter);
        instance.set("a.amp.envMode", amp);
        s.settle();
        juce::StringArray found;
        for (auto* c : s.all<Caption>())
            if (juce::StringArray { "Free source", "Filter and amp", "Filter", "Amp" }.contains(c->text())
                && s.areaOf(*c).getY() > 400)
                found.add(c->text());
        return found;
    };
    CHECK(uses(1, 0) == juce::StringArray { "Free source", "Filter and amp" });
    CHECK(uses(1, 1) == juce::StringArray { "Free source", "Filter" });
    CHECK(uses(0, 0) == juce::StringArray { "Filter", "Amp" });
}
