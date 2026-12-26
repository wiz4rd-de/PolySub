// AC-N1.2: the audio callback neither allocates nor locks nor touches files. A program of its own, because
// it replaces the allocation functions.

#include "Instance.h"
#include "Scenarios.h"
#include "Watch.h"

#include <cstdio>
#include <mutex>
#include <random>

using namespace polysub;
using namespace polysub::test;

namespace
{
/** The patch of a benchmark in the parameters of the plugin. */
void put(Instance& instance, const EnginePatch& patch)
{
    for (int i = 0; i < numParams; ++i)
        instance.session().change(i, patch.positions[static_cast<size_t>(i)]);
    instance.session().update();
}
} // namespace

TEST_CASE("The detector sees what it has to see")
{
    static volatile int size = 100;
    static char* volatile bytes; // keeps the compiler from leaving the pair out
    watch::begin();
    bytes = new char[static_cast<size_t>(size)];
    delete[] bytes;
    const auto calls = watch::end();
    CHECK(calls.find("new") != std::string::npos);
    CHECK(calls.find("delete") != std::string::npos);
    watch::begin();
    CHECK(watch::end().empty());
    if (watch::seesSystemCalls())
    {
        std::mutex mutex;
        watch::begin();
        mutex.lock();
        mutex.unlock();
        CHECK(watch::end() == "pthread_mutex_lock");
        watch::begin();
        static void* volatile block;
        block = std::malloc(static_cast<size_t>(size));
        std::free(block);
        CHECK_FALSE(watch::end().empty());
    }
}

TEST_CASE("AC-N1.2 no allocation, lock or file access while rendering")
{
    Folders folders;
    Instance instance;
    auto& processor = *instance.processor;
    juce::AudioBuffer<float> buffer(2, 256);
    juce::MidiBuffer midi;
    midi.ensureSize(4096);
    std::mt19937 random(3);
    std::string calls;
    const auto render = [&](int blocks, bool automates)
    {
        for (int i = 0; i < blocks && calls.empty(); ++i)
        {
            midi.clear();
            if (automates && i % 3 == 0)
            {
                midi.addEvent(cc(1, static_cast<int>(random() % 128)), 10);
                midi.addEvent(cc(74, static_cast<int>(random() % 128)), 100);
                midi.addEvent(juce::MidiMessage::pitchWheel(1, static_cast<int>(random() % 16384)), 130);
                midi.addEvent(juce::MidiMessage::channelPressureChange(1, static_cast<int>(random() % 128)), 200);
                midi.addEvent(off(36 + static_cast<int>(random() % 48)), 210);
                midi.addEvent(on(36 + static_cast<int>(random() % 48)), 220);
            }
            watch::begin();
            if (automates)
                for (int n = 0; n < 5; ++n) // hosts do this on the audio thread
                    processor.parameter(static_cast<int>(random() % static_cast<unsigned>(numParams)))
                        .setValue(static_cast<float>(random() % 1001) / 1000.0f);
            processor.processBlock(buffer, midi);
            calls = watch::end();
        }
    };

    for (int style = 0; style < numStyles && calls.empty(); ++style)
    {
        INFO("Full load, " << styleTexts(style).label);
        const auto scenario = bench::fullLoad(static_cast<Style>(style));
        put(instance, scenario.patch);
        for (const auto& e : scenario.notes)
            midi.addEvent(on(e.a, e.b), 0);
        watch::begin();
        processor.processBlock(buffer, midi);
        calls = watch::end();
        render(200, false);
        CHECK(calls.empty());
        CHECK(processor.monitor.voices == 32);
    }
    INFO("calls: " << calls);
    render(2000, true); // about 11 s with random values everywhere, arpeggiator and learning included
    CHECK(calls.empty());

    // Loading patches from the other thread, all notes off, learning and program changes.
    for (int i = 0; i < 16 && calls.empty(); ++i)
    {
        instance.session().loadPreset(instance.session().presets().all()[static_cast<size_t>(i)]);
        if (i % 4 == 1)
            instance.session().learnController(idOf("a.flt.reso"));
        if (i % 4 == 3)
            instance.session().toggleChordLearning(0);
        render(20, true);
        midi.clear();
        midi.addEvent(juce::MidiMessage::programChange(1, i), 0);
        midi.addEvent(juce::MidiMessage::allNotesOff(1), 3);
        midi.addEvent(juce::MidiMessage::allSoundOff(1), 9);
        watch::begin();
        processor.processBlock(buffer, midi);
        calls += watch::end();
        instance.session().update();
    }
    CHECK(calls.empty());
}
