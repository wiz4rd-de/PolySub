// The host side of the plugin: parameters, state, buses, rendering.

#include "Instance.h"
#include "ParameterDocs.h"

using namespace polysub;
using namespace polysub::test;
using namespace tmpl_test;

namespace
{
struct Counter final : juce::AudioProcessorParameter::Listener
{
    void parameterValueChanged(int, float) override { ++values; }
    void parameterGestureChanged(int, bool starts) override { ++(starts ? begins : ends); }
    int values = 0, begins = 0, ends = 0;
};
} // namespace

TEST_CASE("AC-D1.1 the host sees the parameters of the table")
{
    Folders folders;
    Instance i;
    const auto& list = i.processor->getParameters();
    REQUIRE(list.size() == 832);
    REQUIRE(numParams == 832);
    for (int n = 0; n < numParams; ++n)
    {
        const auto& info = paramInfo(n);
        auto* p = dynamic_cast<juce::RangedAudioParameter*>(list[n]);
        REQUIRE(p != nullptr);
        CHECK(p->getParameterID() == juce::String(info.id));
        CHECK(p->getVersionHint() == (n < 820 ? 1 : 2));
        CHECK(p->isDiscrete() == info.isDiscrete());
        CHECK(p->isAutomatable());
        CHECK(static_cast<double>(p->getValue()) == Approx(info.defaultPosition).margin(1e-6));
        CHECK(juce::exactlyEqual(p->getValue(), p->getDefaultValue()));
        if (info.isDiscrete())
            CHECK(p->getNumSteps() == info.numSteps());
    }
    // Later parameters stand behind those of the first release, first layer A, then layer B.
    CHECK(paramInfo(819).id == "p.arp.target");
    for (const auto& [n, id] : { std::pair { 820, "a.fx1.j6Motion" }, { 821, "a.fx2.j6Motion" }, { 822, "a.hpf.j6Step" },
                                { 823, "a.fx1.p6Output" }, { 824, "a.fx2.p6Output" }, { 825, "a.osc.constantSum" },
                                { 826, "b.fx1.j6Motion" }, { 827, "b.fx2.j6Motion" }, { 828, "b.hpf.j6Step" },
                                { 829, "b.fx1.p6Output" }, { 830, "b.fx2.p6Output" }, { 831, "b.osc.constantSum" } })
    {
        CHECK(paramInfo(n).id == id);
        CHECK(layerParam(layerOf(n), localOf(n)) == n);
        CHECK(layerOf(n) == (n < 826 ? 0 : 1));
    }
    CHECK(list[826]->getName(100) == "B Effect 1 chorus I+II motion");
    CHECK(list[0]->getName(100) == "A " + juce::String(paramInfo(0).name));

    const juce::File docs(juce::String(POLYSUB_SOURCE_DIR) + "/docs/PARAMETERS.md");
    CHECK(docs.loadFileAsString().replace("\r\n", "\n") == toJuce(parameterDocs()));
}

TEST_CASE("AC-P2.1 a state round trip restores everything and renders the same samples")
{
    Folders folders;
    Instance a;
    a.session().loadPreset(a.session().presets().all()[a.session().presets().indexOf(false, "Prophet sync delay") == 0 ? 1u : 0u]);
    juce::Random random(17);
    for (int n = 0; n < numParams; ++n)
        if (random.nextInt(4) == 0 && localOf(n) != lp::layerLevel && !(layerOf(n) == 2 && localOf(n) == pp::keyMode))
            a.session().change(n, random.nextDouble());
    a.set("a.osc1.level", 1);
    a.set("p.keyMode", 1);
    a.session().setTexts({ "R\xc3\xb6hre", "Lead", "Me", "A \"comment\" <with> marks & more" });
    a.session().selectLayer(1);
    a.session().loadPreset(a.session().presets().all()[5]); // into layer B
    a.session().toggleChordLearning(1);
    a.play(0.05, { on(60), on(64), on(71) });
    a.play(0.05, { off(60), off(64), off(71) });
    a.session().changeSettings(
        [](Settings& s)
        {
            s.masterTune = 12.5;
            s.oversampling = 4;
            s.velocityCurve = 2;
            s.softTakeover = true;
            s.ccMap[33] = 700;
            s.ccMap[7] = -1;
            s.scale = 150;
            s.animations = false;
            s.programChange = false;
        });
    a.session().selectView(View::Matrix);
    a.run(0.05);
    const auto saved = saveState(*a.processor);

    Instance b;
    loadState(*b.processor, saved);
    CHECK(b.positions() == a.positions());
    CHECK(b.session().texts() == a.session().texts());
    CHECK(b.session().texts().comment == "A \"comment\" <with> marks & more");
    CHECK(b.session().chords() == a.session().chords());
    CHECK(b.session().chords()[1] == makeChord({ 0, 4, 11 }));
    CHECK(b.session().settings() == a.session().settings());
    CHECK(b.session().layer() == 1);
    CHECK(b.session().view() == View::Matrix);
    CHECK(b.session().isModified());
    CHECK(b.session().origin() == a.session().origin());
    CHECK(b.session().loadTarget() == a.session().loadTarget());
    CHECK(b.processor->getLatencySamples() == 19 + 48);
    CHECK(saveState(*b.processor) == saved);

    // Both start from the same place: the first instance is prepared again.
    a.renderer.reprepare(48000, { 256 });
    b.renderer.reprepare(48000, { 256 });
    juce::MidiBuffer midi;
    for (int n = 0; n < 12; ++n)
    {
        midi.addEvent(on(40 + 3 * n, 60 + 5 * n), n * 9000);
        midi.addEvent(off(40 + 3 * n), n * 9000 + 20000);
    }
    const auto x = a.run(5, midi), y = b.run(5, midi);
    CHECK(x.getMagnitude(0, x.getNumSamples()) > 0.001f);
    CHECK(isIdentical(x, 0, 0, y, 0, 0, x.getNumSamples()));
    CHECK(isIdentical(x, 1, 0, y, 1, 0, x.getNumSamples()));
}

TEST_CASE("AC-P1.1 states with missing, unknown and damaged content")
{
    Folders folders;
    Instance i;
    i.set("a.flt.reso", 0.7);
    i.session().setTexts({ "Before", "Pad", {}, {} });
    const auto before = i.positions();
    const char garbage[] = "definitely not a plugin state";
    i.processor->setStateInformation(garbage, sizeof(garbage));
    loadState(*i.processor, stateFromXml(R"(<Other><PARAM id="a.flt.reso" value="0.1"/></Other>)"));
    CHECK(i.positions() == before);
    CHECK(i.session().texts().name == "Before");

    // From a newer version: known content is used, the rest ignored, missing values are defaults.
    loadState(*i.processor, stateFromXml(R"(<PolySub stateVersion="9" patchName="New" fancy="1" chordA="7 0 99 x">
        <PARAM id="a.osc1.style" value="99"/><PARAM id="a.flt.cutoff" value="-3"/><PARAM id="z.unknown" value="1"/></PolySub>)"));
    CHECK(i.session().texts().name == "New");
    CHECK(i.value("a.osc1.style") == 8);
    CHECK(i.pos("a.flt.cutoff") == 0);
    CHECK(i.pos("a.flt.reso") == 0);
    CHECK(i.session().chords()[0] == makeChord({ 0, 7 }));
    CHECK(i.session().settings() == Settings());
}

TEST_CASE("AC-P1.1 a state of 1.1.0 gets the defaults of later parameters")
{
    Folders folders;
    Instance i;
    i.set("a.fx1.j6Motion", 1);
    i.set("b.fx2.j6Motion", 1);
    i.set("a.hpf.j6Step", 3);
    i.set("b.fx1.p6Output", 1);
    loadState(*i.processor, stateFromXml(R"(<PolySub stateVersion="1"><PARAM id="a.fx1.type" value="3"/></PolySub>)"));
    CHECK(i.value("a.fx1.type") == 3);
    CHECK(i.value("a.fx1.j6Motion") == 0);
    CHECK(i.value("b.fx2.j6Motion") == 0);
    CHECK(i.value("a.hpf.j6Step") == 0);
    CHECK(i.value("b.fx1.p6Output") == 0);
}

TEST_CASE("AC-P1.2 a state of 1.1.0 keeps its voice mode")
{
    Folders folders;
    for (int mode = 0; mode < 3; ++mode)
    {
        Instance i;
        i.set("b.voice.mono", 3);
        loadState(*i.processor, stateFromXml(R"(<PolySub stateVersion="1"><PARAM id="a.voice.mono" value=")"
                                             + juce::String(mode) + R"(.0"/></PolySub>)"));
        CHECK(i.value("a.voice.mono") == mode);
        CHECK(i.value("b.voice.mono") == 0);
        loadState(*i.processor, saveState(*i.processor));
        CHECK(i.value("a.voice.mono") == mode);
    }
}

TEST_CASE("AC-P1.2 a state of version 1 keeps its times, rates and speeds")
{
    Folders folders;
    Instance i;
    loadState(*i.processor, stateFromXml(R"(<PolySub stateVersion="1">
        <PARAM id="a.env1.style" value="4"/><PARAM id="a.env1.release" value="0.5"/><PARAM id="a.env1.sustain" value="0.25"/>
        <PARAM id="b.env2.style" value="3"/><PARAM id="b.env2.attack" value="0.5"/>
        <PARAM id="a.lfo1.style" value="5"/><PARAM id="a.lfo1.rate" value="0.5"/><PARAM id="a.lfo2.rate" value="0.5"/>
        <PARAM id="b.lfo1.style" value="4"/><PARAM id="b.lfo1.rate" value="0.5"/>
        <PARAM id="b.lfo2.style" value="8"/><PARAM id="b.lfo2.rate" value="0.75"/>
        <PARAM id="a.fx1.type" value="6"/><PARAM id="a.fx1.speed" value="0.5"/>
        <PARAM id="a.ring.speed" value="0.5"/><PARAM id="p.arp.rate" value="0.5"/></PolySub>)"));
    CHECK(envDecayTime(4, i.pos("a.env1.release")) == Approx(std::sqrt(0.001 * 20)).epsilon(1e-4));
    CHECK(envAttackTime(3, i.pos("b.env2.attack")) == Approx(std::sqrt(0.001 * 10)).epsilon(1e-4));
    CHECK(lfoRateHz(5, i.pos("a.lfo1.rate")) == Approx(std::sqrt(0.7 * 60)).epsilon(1e-4));
    CHECK(lfoRateHz(4, i.pos("b.lfo1.rate")) == Approx(std::sqrt(0.05 * 40)).epsilon(1e-4));
    CHECK(lfoRateHz(8, i.pos("b.lfo2.rate")) == Approx(0.1 * std::pow(1000.0, 0.75)).epsilon(1e-4));
    CHECK(fxRateHz(6, i.pos("a.fx1.speed")) == Approx(0.6).epsilon(1e-4));
    CHECK(i.value("a.ring.speed") == Approx(std::sqrt(0.5 * 3000)).epsilon(1e-4));
    CHECK(i.value("p.arp.rate") == Approx(std::sqrt(50.0)).epsilon(1e-4));
    CHECK(i.pos("a.env1.sustain") == 0.25);
    CHECK(i.pos("a.lfo2.rate") == 0.5); // J8, whose range is the same

    // Saved again it has today's version, and nothing is converted twice.
    const auto positions = i.positions();
    const auto saved = saveState(*i.processor);
    loadState(*i.processor, saved);
    CHECK(i.positions() == positions);

    // The whole range of the CS LFO rate and of the ring modulator speed
    for (const double x : { 0.0, 0.3, 0.8, 1.0 })
    {
        CAPTURE(x);
        const juce::String at(x);
        loadState(*i.processor, stateFromXml(R"(<PolySub stateVersion="1"><PARAM id="b.lfo2.style" value="5"/><PARAM id="b.lfo2.rate" value=")"
                                             + at + R"("/><PARAM id="b.ring.speed" value=")" + at + R"("/></PolySub>)"));
        CHECK(lfoRateHz(5, i.pos("b.lfo2.rate")) == Approx(0.7 * std::pow(60 / 0.7, x)).epsilon(1e-4));
        CHECK(i.value("b.ring.speed") == Approx(0.5 * std::pow(6000.0, x)).epsilon(1e-4));
    }
}

TEST_CASE("AC-P1.3 a state of version 2 keeps the sweep of its pulse width")
{
    Folders folders;
    Instance i;
    for (const char* version : { "1", "2" })
    {
        loadState(*i.processor, stateFromXml(R"(<PolySub stateVersion=")" + juce::String(version) + R"(">
            <PARAM id="a.osc1.style" value="1"/><PARAM id="a.osc1.pwmSrc" value="1"/><PARAM id="a.osc1.pw" value="0.5"/><PARAM id="a.osc1.pwmDepth" value="0.375"/>
            <PARAM id="b.osc3.style" value="2"/><PARAM id="b.osc3.pwmSrc" value="1"/><PARAM id="b.osc3.pw" value="0.5"/><PARAM id="b.osc3.pwmDepth" value="0.375"/>
            </PolySub>)"));
        CHECK(i.pos("a.osc1.pw") == 0.125);
        CHECK(i.pos("a.osc1.pwmDepth") == 0.75);
        CHECK(i.pos("b.osc3.pw") == 0.5);
        CHECK(i.pos("b.osc3.pwmDepth") == 0.375);
        const auto positions = i.positions();
        loadState(*i.processor, saveState(*i.processor)); // not converted twice
        CHECK(i.positions() == positions);
    }
}

TEST_CASE("R-P2 a state set or read by another thread")
{
    Folders folders;
    Instance a, b;
    a.set("a.flt.reso", 0.7);
    a.session().setTexts({ "Threaded", "Pad", {}, {} });
    const auto saved = saveState(*a.processor);
    juce::MemoryBlock again;
    std::thread(
        [&]
        {
            loadState(*b.processor, saved);
            again = saveState(*b.processor);
        })
        .join();
    CHECK(again == saved);
    b.session().update();
    CHECK(b.session().texts().name == "Threaded");
    CHECK(b.positions() == a.positions());
    CHECK(saveState(*b.processor) == saved);
}

TEST_CASE("Bus layouts: one mono or stereo output and nothing else")
{
    Folders folders;
    PolySubAudioProcessor p;
    using Set = juce::AudioChannelSet;
    CHECK(p.checkBusesLayoutSupported(makeLayout({}, { Set::stereo() })));
    CHECK(p.checkBusesLayoutSupported(makeLayout({}, { Set::mono() })));
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({}, { Set::disabled() })));
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({}, { Set::create5point1() })));
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({}, { Set::stereo(), Set::stereo() })));
    CHECK_FALSE(p.checkBusesLayoutSupported(makeLayout({ Set::stereo() }, { Set::stereo() })));
}

TEST_CASE("Silence without notes at all sample rates and odd block sizes")
{
    Folders folders;
    const auto fs = GENERATE(Catch::Generators::from_range(sampleRates));
    Instance i(fs, oddBlockSizes);
    const auto out = i.run(0.1);
    CHECK(isSilent(out, 0)); // also proves that garbage of the host is cleared
    CHECK(isSilent(out, 1));
}

TEST_CASE("The render does not depend on the block size")
{
    Folders folders;
    juce::MidiBuffer midi;
    midi.addEvent(on(60), 100);
    midi.addEvent(on(67), 5000);
    midi.addEvent(off(60), 12345);
    Instance one(48000, { 256 }), other(48000, oddBlockSizes), tiny(48000, { 1 });
    const auto a = one.run(0.5, midi), b = other.run(0.5, midi), c = tiny.run(0.5, midi);
    CHECK(a.getMagnitude(0, a.getNumSamples()) > 0.05f);
    CHECK(isIdentical(a, 0, 0, b, 0, 0, a.getNumSamples()));
    CHECK(isIdentical(a, 1, 0, c, 1, 0, a.getNumSamples()));
}

TEST_CASE("Mono output is half the sum of left and right")
{
    Folders folders;
    juce::MidiBuffer midi;
    midi.addEvent(on(60), 0);
    PolySubAudioProcessor a, b;
    OfflineRenderer s(a, stereo, 48000, { 256 }), m(b, makeLayout({}, { juce::AudioChannelSet::mono() }), 48000, { 256 });
    for (auto* p : { &a, &b })
        setParameter(*p, "a.layer.pan", 0.9f);
    const auto x = s.render({}, midi, 9600), y = m.render({}, midi, 9600);
    REQUIRE(y.getNumChannels() == 1);
    for (int n = 0; n < 9600; n += 97)
        CHECK(static_cast<double>(y.getSample(0, n)) == Approx(0.5 * static_cast<double>(x.getSample(0, n) + x.getSample(1, n))).margin(1e-6));
}

TEST_CASE("Host bypass gives silence while parameters keep working")
{
    Folders folders;
    Instance i;
    i.play(0.1, { on(60) });
    i.hostSets("a.flt.cutoff", 0.25);
    const auto out = i.renderer.render({}, {}, 4800, true);
    CHECK(isSilent(out, 0));
    CHECK(i.processor->engineForTests().position(idOf("a.flt.cutoff")) == 0.25);
    CHECK(isSilent(i.run(0.1), 0));
}

TEST_CASE("R-E19 the mark beside the meter hears when the limiter works")
{
    Folders folders;
    Instance i;
    i.play(0.3, { on(60, 127) });
    CHECK_FALSE(i.processor->monitor.limited.load());
    i.set("p.volume", 6);
    i.set("a.osc2.level", 1);
    i.set("a.osc3.level", 1);
    const auto out = i.play(0.5, { on(36, 127), on(43, 127), on(48, 127), on(52, 127), on(55, 127), on(64, 127) });
    CHECK(i.processor->monitor.limited.load());
    CHECK(out.getMagnitude(0, out.getNumSamples()) < 0.97f);
}

TEST_CASE("AC-C7.1 no MIDI leaves the plugin")
{
    Folders folders;
    Instance i;
    juce::MidiBuffer midi;
    midi.addEvent(on(60), 0);
    midi.addEvent(cc(74, 3), 10);
    juce::AudioBuffer<float> audio(2, 256);
    i.processor->processBlock(audio, midi);
    CHECK(midi.isEmpty());
    CHECK_FALSE(i.processor->producesMidi());
    midi.addEvent(on(62), 0);
    i.processor->processBlockBypassed(audio, midi);
    CHECK(midi.isEmpty());
}

TEST_CASE("AC-C2.1 controllers move the host parameters")
{
    Folders folders;
    Instance i;
    Counter counter;
    auto& cutoff = i.processor->parameter(idOf("a.flt.cutoff"));
    cutoff.addListener(&counter);
    i.play(0.05, { cc(74, 0) });
    CHECK(i.pos("a.flt.cutoff") == 0);
    CHECK(counter.values == 1); // the host is told once
    i.play(0.05, { cc(74, 127) });
    CHECK(i.pos("a.flt.cutoff") == 1);
    i.play(0.05, { cc(74, 0) });
    CHECK(i.processor->monitor.controllers[74] == 0);
    cutoff.removeListener(&counter);

    const auto map = i.session().settings().ccMap;
    i.session().loadPreset(i.session().presets().all()[3]);
    CHECK(i.session().settings().ccMap == map);
}

TEST_CASE("The host transport drives the tempo and a missing one leaves p.tempo")
{
    Folders folders;
    Instance i;
    ScriptedPlayHead head;
    head.play(0, 90);
    head.setReport(24000, ScriptedPlayHead::Report::timeOnly);
    i.renderer.setPlayHead(&head);
    i.run(0.4);
    CHECK(i.processor->monitor.hasHostTempo);
    CHECK(i.processor->monitor.tempo == Approx(90));
    i.set("p.tempo", 77);
    i.run(0.4);
    CHECK_FALSE(i.processor->monitor.hasHostTempo);
    CHECK(i.processor->monitor.tempo == Approx(77).epsilon(1e-4));
    i.renderer.setPlayHead(nullptr);
}

TEST_CASE("AC-N3.1 company, codes and bundle ID")
{
    const auto code = [](juce::uint32 c)
    {
        juce::String text;
        for (int shift = 24; shift >= 0; shift -= 8)
            text += static_cast<juce::juce_wchar>((c >> shift) & 0xff);
        return text;
    };
    CHECK(juce::String(JucePlugin_Manufacturer) == "Marco Funk");
    CHECK(code(JucePlugin_ManufacturerCode) == "Mfnk");
    CHECK(code(JucePlugin_PluginCode) == "Psub");
    CHECK(juce::String(JUCE_STRINGIFY(JucePlugin_CFBundleIdentifier)) == "com.marcofunk.PolySub");
    CHECK(juce::String(JucePlugin_Name) == "PolySub");
    CHECK(juce::String(JucePlugin_ManufacturerWebsite) == "https://github.com/wiz4rd-de");
    CHECK(JucePlugin_IsSynth == 1);
    CHECK(JucePlugin_ProducesMidiOutput == 0);
    // The template's placeholder check is part of the configuration and looks for these two.
    const auto settings = juce::File(POLYSUB_SOURCE_DIR).getChildFile("CMakeLists.txt").loadFileAsString();
    CHECK(settings.contains("set(TEMPLATE_MANUFACTURER_CODE \"Mfnk\")"));
    CHECK(settings.contains("com.marcofunk"));
    // The project and the plugin have the same version.
    CHECK(settings.contains("    VERSION " JucePlugin_VersionString));
}

TEST_CASE("AC-N4.1 the engine library knows nothing of JUCE")
{
    // PolySubCoreTests builds and runs it without JUCE; this looks at the sources.
    const auto files = juce::File(POLYSUB_SOURCE_DIR).getChildFile("plugins/PolySub/core").findChildFiles(juce::File::findFiles, true);
    CHECK(files.size() > 15);
    for (const auto& f : files)
    {
        INFO(f.getFileName());
        CHECK_FALSE(f.loadFileAsString().containsIgnoreCase("#include <juce"));
        CHECK_FALSE(f.loadFileAsString().containsIgnoreCase("#include \"juce"));
        CHECK_FALSE(f.loadFileAsString().contains("juce::"));
    }
}
