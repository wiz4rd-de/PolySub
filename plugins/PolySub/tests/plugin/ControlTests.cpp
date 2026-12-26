// AC-U1 to AC-U5, AC-N5.1: the controls of the editor.

#include "Screen.h"

#include <set>

#if JUCE_WINDOWS
    #define NOMINMAX
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#else
    #include <ctime>
#endif

using namespace polysub;
using namespace polysub::test;

namespace
{
/** Shows every place of the editor that holds controls, one after the other. */
void visitEverything(Screen& s, const std::function<void(const juce::String& place)>& look)
{
    auto& session = s.session();
    const int keyMode = idOf("p.keyMode");
    s->showView(View::Play);
    for (int mode = 0; mode < 3; ++mode)
    {
        session.change(keyMode, paramInfo(keyMode).positionOfIndex(mode));
        s.settle();
        look("Header");
    }
    s->showView(View::Play);
    look("Play");
    s->showView(View::Matrix);
    look("Matrix");
    s->showView(View::Sound);
    constexpr const char* tabs[] = { "Envelopes", "LFOs", "Effects", "Cross-mod", "Perform", "Voice", "Modifiers" };
    for (const auto* tab : tabs)
    {
        s.click(tab);
        const bool hasPages = juce::String(tab) == "Envelopes" || juce::String(tab) == "LFOs";
        for (const auto* page : { "1 + 2", "3 + 4", "5" })
        {
            if (hasPages)
                s.click(page);
            look(tab);
        }
    }
    s.click("Routing");
    look("Routing");
    s.click("Routing");
    s->context().showTuningDialog();
    look("Tuning");
    s->context().closeAll();
    s->context().openCurveDialog(layerParam(session.layer(), lp::vibWheel));
    look("Curve");
    s->context().closeAll();
    s.settle();
}

/** Seconds that the threads of this process have computed. */
double processorTime()
{
#if JUCE_WINDOWS
    FILETIME created, ended, kernel, user;
    GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user);
    const auto seconds = [](const FILETIME& t) { return 1e-7 * (4294967296.0 * t.dwHighDateTime + t.dwLowDateTime); };
    return seconds(kernel) + seconds(user);
#else
    return static_cast<double>(std::clock()) / CLOCKS_PER_SEC;
#endif
}

juce::Rectangle<int> parentArea(Screen& s, const std::string& id, int levels = 1)
{
    auto* c = &s.component(id);
    for (int i = 0; i < levels; ++i)
        c = c->getParentComponent();
    return s.areaOf(*c);
}

void checkSize(juce::Rectangle<int> area, int width, int height)
{
    INFO(area.toString());
    if (width > 0)
        CHECK(std::abs(area.getWidth() - width) <= 8);
    if (height > 0)
        CHECK(std::abs(area.getHeight() - height) <= 8);
}
} // namespace

TEST_CASE("AC-U1.1 every parameter has exactly one control in its place")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    std::map<juce::String, std::set<juce::Component*>> controls;
    std::map<juce::String, std::set<juce::String>> places;
    const juce::Rectangle<int> whole(0, 0, 1280, 800);
    for (int layer = 0; layer < 2; ++layer)
    {
        s.session().selectLayer(layer);
        s.settle();
        visitEverything(s,
                        [&](const juce::String& place)
                        {
                            std::map<juce::String, int> seen;
                            Screen::visit(s->content(),
                                          [&](juce::Component& c)
                                          {
                                              const auto id = c.getComponentID();
                                              if (id.isEmpty() || !c.isShowing())
                                                  return;
                                              INFO(place << ": " << id);
                                              ++seen[id];
                                              controls[id].insert(&c);
                                              places[id].insert(place);
                                              const auto area = s.areaOf(c);
                                              CHECK(whole.contains(area));
                                              CHECK(area.getWidth() >= 24);
                                              CHECK(area.getHeight() >= 24);
                                              CHECK(c.getTitle().isNotEmpty());
                                              if (auto* control = dynamic_cast<ParamControl*>(&c))
                                                  CHECK(control->label().isNotEmpty());
                                          });
                            for (const auto& [id, count] : seen)
                            {
                                INFO(place << ": " << id);
                                CHECK(count == 1);
                            }
                        });
    }
    CHECK(controls.size() == static_cast<size_t>(numParams));
    for (int i = 0; i < numParams; ++i)
    {
        const auto& info = paramInfo(i);
        const juce::String id = info.id;
        INFO(id << " belongs to " << info.panel);
        REQUIRE(controls.contains(id));
        const juce::String panel = info.panel;
        const int local = localOf(i);
        if (panel == "Tuning" || (isLayerParam(i) && local == lp::vibCurve))
        {
            CHECK(places[id] == std::set<juce::String> { panel == "Tuning" ? "Tuning" : "Curve" });
            continue;
        }
        CHECK(controls[id].size() == 1);
        bool isRouting = false;
        for (int n = 0; n < 3 && isLayerParam(i); ++n)
            isRouting = isRouting || (local >= lp::osc(n, lp::OscLfoSw) && local <= lp::osc(n, n == 0 ? lp::OscBendSw : lp::OscLow));
        if (isRouting)
            CHECK(places[id] == std::set<juce::String> { "Routing" });
        else if (panel == "Oscillators" || panel == "Filter" || panel == "Amp")
            CHECK(places[id].size() == 10); // the seven tabs, Routing, and behind the curve and tuning dialogs
        else if (panel == "Header")
            CHECK(places[id].contains("Header"));
        else
            CHECK((places[id].contains(panel) && !places[id].contains(panel == "Play" ? "Matrix" : "Play")));
    }
}

TEST_CASE("AC-U1.1 the areas have the sizes of the approved mockup")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    CHECK(s.areaOf(s->header()) == juce::Rectangle<int>(0, 0, 1280, 56));
    CHECK(s.areaOf(s->statusLine()) == juce::Rectangle<int>(0, 772, 1280, 28));
    checkSize(s.areaOf(*s->playView().browser().searchField().getParentComponent()), 384, 0);
    checkSize(parentArea(s, "p.arp.on"), 352, 0);
    checkSize(s.areaOf(s.named("Keyboard")), 0, 120);

    s->showView(View::Sound);
    checkSize(parentArea(s, "a.osc1.style"), 172, 348);
    checkSize(parentArea(s, "a.osc1.style", 2), 664, 348);
    checkSize(parentArea(s, "a.flt.style"), 408, 348);
    checkSize(parentArea(s, "a.amp.pan"), 160, 348);
    checkSize(parentArea(s, "a.env1.attack"), 620, 230);
    checkSize(parentArea(s, "a.env2.attack"), 620, 230);
    checkSize(s.areaOf(s.component("a.flt.cutoff")), 52, 0);
    checkSize(s.areaOf(s.component("a.flt.style")), 0, 28);
    checkSize(s.areaOf(s.component("a.hpf.link")), 0, 26);
    checkSize(s.areaOf(s.component("a.osc1.saw")), 0, 26);
    checkSize(s.areaOf(s.component("a.osc.lfoCurve")), 0, 24);
    checkSize(s.areaOf(*s.all<SourceChip>().front()), 0, 36);
    s.click("LFOs");
    checkSize(parentArea(s, "a.lfo1.rate"), 620, 230);
    s.click("Effects");
    for (const auto& [id, width] : { std::pair { "a.ring.on", 192 }, { "a.res.on", 192 }, { "a.fx1.type", 196 }, { "a.fx2.type", 196 }, { "a.dly.on", 440 } })
        checkSize(parentArea(s, id), width, 230);
    s.click("Perform");
    for (const auto& [id, width] : { std::pair { "a.vib.rate", 446 }, { "a.bend.up", 240 }, { "a.press.cutoff", 190 }, { "a.kbd.brillLow", 348 } })
        checkSize(parentArea(s, id), width, 230);
    checkSize(s.areaOf(s.component("a.vib.rate")), 72, 0);
    s.click("Voice");
    for (const auto& [id, width] : { std::pair { "a.voice.count", 548 }, { "a.glide.time", 300 }, { "a.layer.pan", 384 } })
        checkSize(parentArea(s, id), width, 230);
    s.click("Modifiers");
    checkSize(parentArea(s, "a.ramp1.time", 2), 360, 230);
    checkSize(parentArea(s, "a.trk1.src"), 680, 230);
    checkSize(parentArea(s, "a.trk1.p1"), 200, 0);
    checkSize(parentArea(s, "a.lag.rate"), 192, 230);
    s->context().openCharacterChooser(lp::fltStyle, "Filter");
    checkSize(s.dialog<CharacterChooser>().box(), 872, 0);
    s->context().closeAll();

    s->showView(View::Matrix);
    const auto captions = s.all<Caption>();
    const auto title = std::find_if(captions.begin(), captions.end(), [](const Caption* c) { return c->text() == "Set on the panel"; });
    REQUIRE(title != captions.end());
    checkSize(s.areaOf(*(*title)->getParentComponent()), 352, 0);
}

TEST_CASE("AC-U2.1 operating a knob")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    const std::string id = "a.flt.reso";
    auto& knob = s.component(id);
    const int index = idOf(id);
    GestureLog log(*instance.processor);
    const auto reset = [&]
    {
        instance.setPos(id, 0.5);
        s.settle();
        log.clear();
    };
    const auto isOneGesture = [&] { return log.begins == std::map<int, int> { { index, 1 } } && log.ends == log.begins; };

    reset();
    s.press(s.centre(knob));
    CHECK(log.begins.empty());
    s.dragBy(0, -100);
    CHECK(log.ends.empty());
    s.release();
    CHECK(instance.pos(id) == 1.0);
    CHECK(isOneGesture());

    reset();
    s.press(s.centre(knob), juce::ModifierKeys::shiftModifier);
    s.dragBy(0, -100, juce::ModifierKeys::shiftModifier);
    s.release();
    CHECK(instance.pos(id) == Approx(0.55).margin(1e-6));
    CHECK(isOneGesture());

    reset();
    double now = 1000;
    s.session().clock = [&now] { return now; };
    s.wheel(knob, true);
    CHECK(instance.pos(id) == Approx(0.51).margin(1e-6));
    CHECK(log.begins.at(index) == 1);
    CHECK(log.ends.empty());
    now += 499;
    s.settle();
    CHECK(log.ends.empty());
    now += 2;
    s.settle();
    CHECK(isOneGesture());
    s.wheel(knob, false, juce::ModifierKeys::shiftModifier);
    now += 501;
    s.settle();
    CHECK(instance.pos(id) == Approx(0.509).margin(2e-6));

    reset();
    s.doubleClick(knob);
    CHECK(instance.pos(id) == paramInfo(index).defaultPosition);
    CHECK(isOneGesture());

    s.focus(knob);
    const auto keyMoves = [&](int code, int modifiers, double expected)
    {
        reset();
        INFO("key " << code);
        CHECK(s.key(code, modifiers));
        now += 501;
        s.settle();
        CHECK(instance.pos(id) == Approx(expected).margin(1e-6));
        CHECK(isOneGesture());
    };
    using K = juce::KeyPress;
    keyMoves(K::pageUpKey, 0, 0.6);
    keyMoves(K::pageDownKey, 0, 0.4);
    keyMoves(K::upKey, 0, 0.51);
    keyMoves(K::rightKey, 0, 0.51);
    keyMoves(K::downKey, 0, 0.49);
    keyMoves(K::leftKey, 0, 0.49);
    keyMoves(K::upKey, juce::ModifierKeys::shiftModifier, 0.501);
    keyMoves(K::homeKey, 0, 0.0);
    keyMoves(K::endKey, 0, 1.0);
    keyMoves(K::deleteKey, 0, paramInfo(index).defaultPosition);

    auto& cutoff = s.component("a.flt.cutoff");
    const auto enter = [&](const juce::String& text)
    {
        s.rightClick(cutoff);
        s.pick(juce::String::fromUTF8("Enter value\xe2\x80\xa6"));
        auto& entry = s.dialog<ValueEntry>();
        entry.editor().setText(text, false);
        CHECK(entry.editor().hasKeyboardFocus(true));
        log.clear();
        s.key(K::returnKey);
        CHECK(s.popup() == nullptr);
    };
    enter("440 Hz");
    CHECK(instance.value("a.flt.cutoff") == Approx(440).epsilon(1e-4));
    CHECK(log.begins == std::map<int, int> { { idOf("a.flt.cutoff"), 1 } });
    CHECK(log.ends == log.begins);
    const double before = instance.pos("a.flt.cutoff");
    enter("about middle");
    CHECK(instance.pos("a.flt.cutoff") == before);
    CHECK(log.begins.empty());
}

TEST_CASE("AC-U2.1 operating selectors, switches and sliders")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    s.click(s.component("a.flt.mode"));
    CHECK(s.dialog<MenuList>().items().size() == 15);
    s.pick("BP2");
    CHECK(instance.value("a.flt.mode") == 7);
    s.focus(s.component("a.flt.mode"));
    s.key(juce::KeyPress::downKey);
    CHECK(instance.value("a.flt.mode") == 8);
    s.key(juce::KeyPress::upKey);
    CHECK(instance.value("a.flt.mode") == 7);
    s.wheel(s.component("a.flt.mode"), false);
    CHECK(instance.value("a.flt.mode") == 8);

    auto& slope = s.control<MultiSwitch>("a.hpf.mode");
    s.click(s.centre(slope) + juce::Point<float>(30, 0));
    CHECK(instance.value("a.hpf.mode") == 1);
    s.click(s.centre(slope) - juce::Point<float>(30, 0));
    CHECK(instance.value("a.hpf.mode") == 0);

    auto& link = s.component("a.hpf.link");
    s.click(link);
    CHECK(instance.value("a.hpf.link") == 1);
    s.focus(link);
    s.key(juce::KeyPress::spaceKey);
    CHECK(instance.value("a.hpf.link") == 0);

    s.click("Voice");
    auto& voices = s.component("a.voice.count");
    s.focus(voices);
    s.key(juce::KeyPress::upKey);
    CHECK(instance.value("a.voice.count") == 9); // whole numbers

    s->showView(View::Matrix);
    auto& amount = s.component("a.mx01.amt");
    s.press(s.centre(amount));
    s.dragBy(50, 0);
    s.release();
    CHECK(instance.pos("a.mx01.amt") == Approx(0.75).margin(1e-6));
}

TEST_CASE("AC-U3.1 characters and filter modes never change the set of controls")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    const auto controlsNow = [&]
    {
        std::map<juce::String, juce::Rectangle<int>> found;
        for (auto* c : s.all<ParamControl>())
            found[c->getComponentID()] = s.areaOf(*c);
        return found;
    };
    const auto stepThrough = [&](int local)
    {
        const int index = layerParam(0, local);
        const auto controls = controlsNow();
        const auto before = instance.positions();
        INFO(paramInfo(index).id);
        for (int i = 0; i < paramInfo(index).numSteps(); ++i)
        {
            s.session().change(index, paramInfo(index).positionOfIndex(i));
            s.settle();
            CHECK(controlsNow() == controls);
            auto after = instance.positions();
            after[static_cast<size_t>(index)] = before[static_cast<size_t>(index)];
            CHECK(after == before);
        }
    };
    for (int n = 0; n < 3; ++n)
        stepThrough(lp::osc(n, lp::OscStyle));
    stepThrough(lp::fltStyle);
    stepThrough(lp::fltMode);
    for (const auto* tab : { "Envelopes", "LFOs" })
    {
        s.click(tab);
        for (int page = 0; page < 3; ++page)
        {
            s->soundView().showPage(page);
            for (int n = 2 * page; n < juce::jmin(5, 2 * page + 2); ++n)
                stepThrough(juce::String(tab) == "LFOs" ? lp::lfo(n, lp::LfoStyle) : lp::env(n, lp::EnvStyle));
        }
    }
}

TEST_CASE("AC-U3.2 a control without effect is dimmed and still works")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    auto& reso = s.control<Knob>("a.hpf.reso");
    CHECK(instance.value("a.hpf.mode") == 0);
    CHECK(reso.isDimmed());
    s.press(s.centre(reso));
    s.dragBy(0, -40);
    s.release();
    CHECK(instance.pos("a.hpf.reso") == Approx(0.2).margin(1e-6));
    instance.setPos("a.hpf.mode", 1);
    s.settle();
    CHECK_FALSE(reso.isDimmed());

    // The other cases of §5.3.
    const auto isDimmed = [&](const std::string& id)
    {
        s.settle();
        return s.control<ParamControl>(id).isDimmed();
    };
    CHECK(isDimmed("a.osc1.pw"));
    CHECK(isDimmed("a.osc1.pwmSrc"));
    instance.setPos("a.osc1.pulse", 1);
    CHECK_FALSE(isDimmed("a.osc1.pw"));
    CHECK(isDimmed("a.osc1.pwmDepth"));
    instance.set("a.osc1.pwmSrc", 1);
    CHECK_FALSE(isDimmed("a.osc1.pwmDepth"));
    CHECK(isDimmed("a.env1.gated"));
    instance.set("a.env1.trig", 2);
    CHECK_FALSE(isDimmed("a.env1.gated"));
    s.click("LFOs");
    CHECK(isDimmed("a.lfo1.div"));
    CHECK(isDimmed("a.lfo1.phase"));
    CHECK(isDimmed("a.lfo1.sampleSrc"));
    instance.set("a.lfo1.sync", 1);
    CHECK(isDimmed("a.lfo1.rate"));
    CHECK_FALSE(isDimmed("a.lfo1.div"));
    s.click("Effects");
    for (const auto* id : { "a.ring.speed", "a.res.f1", "a.fx1.mix", "a.dly.time", "a.dly.note" })
        CHECK(isDimmed(id));
    instance.set("a.dly.on", 1);
    CHECK_FALSE(isDimmed("a.dly.time"));
    CHECK(isDimmed("a.dly.note"));
    s.click("Voice");
    CHECK(isDimmed("a.voice.priority"));
    CHECK(isDimmed("a.voice.legato"));
    CHECK(isDimmed("a.voice.uniVoices"));
    CHECK(isDimmed("a.glide.time"));
    instance.set("a.voice.mono", 2);
    CHECK(isDimmed("a.voice.assign"));
    CHECK_FALSE(isDimmed("a.voice.uniDetune"));
}

TEST_CASE("AC-U3.3 the header knobs that come and go, and Routing")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    const auto shows = [&](const std::string& id)
    {
        s.settle();
        return !s.allWith(id).empty();
    };
    CHECK_FALSE(shows("p.split"));
    CHECK_FALSE(shows("p.balance"));
    CHECK(s.named("B off").isShowing());
    instance.set("p.keyMode", 1);
    CHECK_FALSE(shows("p.split"));
    CHECK(shows("p.balance"));
    instance.set("p.keyMode", 2);
    CHECK(shows("p.split"));
    CHECK(shows("p.balance"));

    s->showView(View::Sound);
    std::map<juce::String, juce::Rectangle<int>> before;
    for (auto* c : s.all<ParamControl>())
        before[c->getComponentID()] = s.areaOf(*c);
    CHECK(s.all<OscillatorView>().size() == 3);
    s.click("Routing");
    CHECK(s.all<OscillatorView>().empty());
    for (const auto* id : { "a.osc1.lfoSw", "a.osc1.envSw", "a.osc1.bendSw", "a.osc2.kbd", "a.osc2.low", "a.osc3.kbd", "a.osc3.low" })
        CHECK(shows(id));
    for (auto* c : s.all<ParamControl>())
        if (const auto known = before.find(c->getComponentID()); known != before.end())
            CHECK(known->second == s.areaOf(*c));
    s.click("Routing");
    CHECK(s.all<OscillatorView>().size() == 3);
    CHECK_FALSE(shows("a.osc2.kbd"));
}

TEST_CASE("AC-U4.1 the status line shows values in the law of the character")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    instance.setPos("a.env1.attack", 0.5);
    s.moveTo(s.centre(s.component("a.env1.attack")));
    CHECK(s.left() == "Env 1 attack 77.5 ms");
    instance.set("a.env1.style", static_cast<double>(Style::CS));
    s.settle();
    CHECK(s.left() == "Env 1 attack 31.6 ms");

    // A depth names its curve and its controller, a character its reference.
    s.moveTo(s.centre(s.component("a.osc.lfoDepth")));
    CHECK(s.left() == "LFO 1 to pitch 0.00 cents, cubic curve");
    s.moveTo(s.centre(s.component("a.flt.cutoff")));
    CHECK(s.left().endsWith(", CC 74"));
    instance.set("a.flt.style", static_cast<double>(Style::J6));
    s.moveTo(s.centre(s.component("a.flt.style")));
    CHECK(s.left() == "Filter character J6, Roland Juno-6/60");
    CHECK(s.right() == "Click to choose one of nine characters");
    s.moveTo(s.centre(s.named("Set every stage to Yamaha CS-80")));
    CHECK(s.left() == "Init, Other");
    CHECK(s.right() == "Sets every stage and the effects to the Yamaha CS-80. Knob positions stay.");
    s.moveTo({ 1000, 790 });
    CHECK(s.right() == "Drag to turn, Shift for fine, double-click to reset, right-click for MIDI CC");
    s->showView(View::Matrix);
    s.settle();
    CHECK(s.right().isEmpty());
}

#if JUCE_MAC
#include <objc/message.h>
#include <objc/runtime.h>
#endif
TEST_CASE("AC-U5.1 measuring")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    pump(50);
    juce::String text;
    for (int round = 0; round < 3; ++round)
    {
#if JUCE_MAC
        if (round == 1)
        {
            using Send = id (*)(id, SEL);
            using SendText = id (*)(id, SEL, const char*);
            using Begin = id (*)(id, SEL, unsigned long long, id);
            const auto info = reinterpret_cast<Send>(objc_msgSend)(reinterpret_cast<id>(objc_getClass("NSProcessInfo")), sel_registerName("processInfo"));
            const auto why = reinterpret_cast<SendText>(objc_msgSend)(reinterpret_cast<id>(objc_getClass("NSString")), sel_registerName("stringWithUTF8String:"), "test");
            const auto token = reinterpret_cast<Begin>(objc_msgSend)(info, sel_registerName("beginActivityWithOptions:reason:"), 0x00FFFFFFULL | 0xFF00000000ULL, why);
            reinterpret_cast<Send>(objc_msgSend)(token, sel_registerName("retain"));
            pump(200);
        }
#endif
        if (round == 2)
            s->setVisible(false);
        struct Ticks final : juce::Timer
        {
            void timerCallback() override { times.push_back(juce::Time::getMillisecondCounterHiRes()); }
            std::vector<double> times;
        } ticks;
        ticks.startTimer(17);
        auto last = juce::Time::getMillisecondCounterHiRes();
        const auto begin = last;
        text << "\nROUND " << round << " pumps ";
        for (int i = 0; i < 40; ++i)
        {
            if (i % 10 == 5)
            {
                instance.hostSets("a.flt.reso", 0.3 + 0.01 * i);
                text << "[set] ";
            }
            const auto shown = s->shownValues();
            pump(2);
            const auto now = juce::Time::getMillisecondCounterHiRes();
            text << juce::String(now - last, 1) << (shown != s->shownValues() ? "[shown] " : " ");
            last = now;
        }
        text << "\nticks at ";
        for (auto t : ticks.times)
            text << juce::String(t - begin, 1) << " ";
        auto t0 = juce::Time::getMillisecondCounterHiRes();
        s->createComponentSnapshot(s->getLocalBounds());
        text << "\ndrawing all " << juce::String(juce::Time::getMillisecondCounterHiRes() - t0, 1);
        t0 = juce::Time::getMillisecondCounterHiRes();
        juce::Thread::sleep(2);
        text << " sleep 2: " << juce::String(juce::Time::getMillisecondCounterHiRes() - t0, 1);
        t0 = juce::Time::getMillisecondCounterHiRes();
        s->showView(View::Sound);
        text << " refresh " << juce::String(juce::Time::getMillisecondCounterHiRes() - t0, 1);
    }
    FAIL(text);
}

TEST_CASE("AC-U5.1 a change by the host shows within 50 ms")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    s->showView(View::Sound);
    auto& knob = s.control<Knob>("a.flt.reso");
    pump(50);
    // The picture changes without any call from the test: only timers run.
    const auto before = knob.createComponentSnapshot(knob.getLocalBounds());
    const double took = lowestTime([&](int n) { instance.hostSets("a.flt.reso", 0.6 + 0.1 * n); },
                                   [&](int) { return s.session().values().version() == s->shownValues(); });
    WARN("Shown after " << took << " ms");
    CHECK(took <= speedLimit(50));
    CHECK(knob.valueText() == "80.0 %");
    const auto after = knob.createComponentSnapshot(knob.getLocalBounds());
    bool differs = false;
    for (int y = 0; y < after.getHeight() && !differs; ++y)
        for (int x = 0; x < after.getWidth() && !differs; ++x)
            differs = after.getPixelAt(x, y) != before.getPixelAt(x, y);
    CHECK(differs);

    // The pulse of a learning control moves only while animations are on.
    const auto pulseMoves = [&]
    {
        s.session().learnController(idOf("a.flt.reso"));
        s->update(0.1);
        const float first = s->context().pulse;
        s->update(0.3);
        const float second = s->context().pulse;
        s.session().cancelLearning();
        s.settle();
        CHECK(first > 0);
        return !juce::exactlyEqual(first, second);
    };
    CHECK(pulseMoves());
    s.session().changeSettings([](Settings& c) { c.animations = false; });
    CHECK_FALSE(pulseMoves());
}

TEST_CASE("AC-N5.1 every control reports its name and value to screen readers")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    visitEverything(s,
                    [&](const juce::String& place)
                    {
                        for (auto* c : s.all<ParamControl>())
                        {
                            INFO(place << ": " << c->getComponentID());
                            auto* handler = c->getAccessibilityHandler();
                            REQUIRE(handler != nullptr);
                            CHECK(handler->getTitle().isNotEmpty());
                            REQUIRE(handler->getValueInterface() != nullptr);
                            CHECK(handler->getValueInterface()->getCurrentValueAsString() == c->valueText());
                            CHECK(c->valueText().isNotEmpty());
                        }
                        for (auto* c : s.all<Control>())
                        {
                            INFO(place << ": " << c->getTitle());
                            REQUIRE(c->getAccessibilityHandler() != nullptr);
                            CHECK(c->getAccessibilityHandler()->getTitle().isNotEmpty());
                        }
                    });
}

TEST_CASE("AC-N1.4 the open editor at rest")
{
    Folders folders;
    Instance instance;
    Screen s(instance);
    for (const auto view : { View::Play, View::Sound })
    {
        s->showView(view);
        s.settle();
        pump(500);
        const double before = processorTime();
        const auto start = juce::Time::getMillisecondCounterHiRes();
        pump(10000);
        const double percent = 100 * (processorTime() - before) / (0.001 * (juce::Time::getMillisecondCounterHiRes() - start));
        WARN("Idle editor: " << percent << " % of one core");
        CHECK(percent <= speedLimit(5));
    }
}

TEST_CASE("Limits for opening the editor, loading a preset and memory")
{
    Folders folders;
    const auto now = [] { return juce::Time::getMillisecondCounterHiRes(); };
#if JUCE_LINUX
    const auto usedMegabytes = []
    {
        const auto words = juce::StringArray::fromTokens(juce::File("/proc/self/statm").loadFileAsString(), false);
        return words[1].getDoubleValue() * 4096 / 1e6;
    };
    const double before = usedMegabytes();
#endif
    Instance instance;
    auto start = now();
    auto editor = std::make_unique<PolySubEditor>(*instance.processor);
    const auto picture = editor->createComponentSnapshot(editor->getLocalBounds());
    const double opening = now() - start;
    CHECK(picture.isValid());

    instance.play(0.5, { on(60) });
    start = now();
    instance.session().loadPreset(instance.session().presets().all().front());
    editor->update(0.03);
    instance.play(0.02, { on(64) });
    const double loading = now() - start;
    CHECK(instance.processor->monitor.voices > 0);
#if JUCE_LINUX
    const double memory = usedMegabytes() - before;
    WARN("Memory of one instance with its editor: " << memory << " MB");
    CHECK(memory <= 200);
#endif
    WARN("Opening the editor: " << opening << " ms, loading a preset: " << loading << " ms and up to 10 ms of fade");
    CHECK(opening <= speedLimit(500));
    CHECK(loading <= speedLimit(40));
}
