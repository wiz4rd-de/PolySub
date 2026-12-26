#pragma once

// One plugin instance with preset and settings folders of its own.

#include "PluginProcessor.h"
#include "Session.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <tmpl_test/OfflineRenderer.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace polysub::test
{

using Catch::Approx;

inline const auto stereo = tmpl_test::makeLayout({}, { juce::AudioChannelSet::stereo() });

/** A temporary place for presets and settings, removed at the end. */
struct Folders
{
    Folders() : root(juce::File::createTempFile("polysub-test"))
    {
        root.createDirectory();
        places::useRootForTests(root);
    }
    ~Folders()
    {
        places::useRootForTests({});
        root.deleteRecursively();
    }
    Folders(const Folders&) = delete;
    Folders& operator=(const Folders&) = delete;
    juce::File root;
};

inline int idOf(const std::string& id)
{
    const int i = findParam(id);
    if (i < 0)
        throw std::invalid_argument("unknown parameter " + id);
    return i;
}

struct Instance
{
    explicit Instance(double sampleRate = 48000, std::vector<int> blocks = { 256 })
        : processor(std::make_unique<PolySubAudioProcessor>()), renderer(*processor, stereo, sampleRate, std::move(blocks))
    {
    }
    Session& session() { return processor->session(); }
    double pos(const std::string& id) { return session().position(idOf(id)); }
    double value(const std::string& id) { return session().value(idOf(id)); }
    void set(const std::string& id, double value) { session().change(idOf(id), paramInfo(idOf(id)).positionOf(value)); }
    void setPos(const std::string& id, double x) { session().change(idOf(id), x); }
    /** As a host automates it. */
    void hostSets(const std::string& id, double x) { processor->parameter(idOf(id)).setValue(static_cast<float>(x)); }

    juce::AudioBuffer<float> run(double seconds, const juce::MidiBuffer& midi = {})
    {
        auto out = renderer.render({}, midi, static_cast<int>(seconds * renderer.getSampleRate()));
        session().update();
        return out;
    }
    juce::AudioBuffer<float> play(double seconds, std::initializer_list<juce::MidiMessage> messages)
    {
        juce::MidiBuffer midi;
        for (const auto& m : messages)
            midi.addEvent(m, 0);
        return run(seconds, midi);
    }
    /** Loads the current state once more, which starts a new undo history. */
    void forgetSteps()
    {
        juce::MemoryBlock state;
        processor->getStateInformation(state);
        processor->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        session().update();
    }
    std::vector<float> positions() { return tmpl_test::parameterValues(*processor); }

    std::unique_ptr<PolySubAudioProcessor> processor;
    tmpl_test::OfflineRenderer renderer;
};

inline juce::MidiMessage on(int note, int velocity = 100)
{
    return juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(velocity));
}
inline juce::MidiMessage off(int note) { return juce::MidiMessage::noteOff(1, note); }
inline juce::MidiMessage cc(int number, int value) { return juce::MidiMessage::controllerEvent(1, number, value); }

/** Lets timers and messages run. */
inline void pump(int milliseconds) { juce::MessageManager::getInstance()->runDispatchLoopUntil(milliseconds); }

/** Runs until every message posted so far has arrived. A fixed time is not enough for that: a slow message,
    such as painting under the sanitizers, can use it up while others still wait behind it. */
inline void pumpPosted()
{
    const auto arrived = std::make_shared<bool>(false);
    juce::MessageManager::callAsync([arrived] { *arrived = true; });
    const auto start = juce::Time::getMillisecondCounterHiRes();
    do
        pump(1);
    while (!*arrived && juce::Time::getMillisecondCounterHiRes() - start < 5000);
    CHECK(*arrived);
}

/** Milliseconds until `isDone(n)` holds after `change(n)`; the lowest of three, as for the benchmarks
    (§9.1), because other programs run on the same machine. */
template <typename Change, typename Done>
double lowestTime(Change change, Done isDone)
{
    double lowest = 10000;
    for (int n = 0; n < 3; ++n)
    {
        pump(50);
        const auto start = juce::Time::getMillisecondCounterHiRes();
        change(n);
        while (!isDone(n) && juce::Time::getMillisecondCounterHiRes() - start < 2000)
            pump(2);
        if (isDone(n))
            lowest = juce::jmin(lowest, juce::Time::getMillisecondCounterHiRes() - start);
    }
    return lowest;
}

/** Milliseconds until the editor shows a change: `lowestTime`, except on macOS. The virtual Macs of the CI
    deliver a timer of 17 ms after 35 to 140 ms and a sleep of 2 ms after 10 to 17 ms, so a clock would
    measure the machine. There, the time is counted in ticks of a timer with the period of the editor's. */
template <typename Change, typename Done>
double timeToShow(Change change, Done isDone)
{
#if JUCE_MAC
    struct Ticks final : juce::Timer
    {
        // One pump can last for several ticks. The tick that shows the change is the last one that counts.
        void timerCallback() override
        {
            if (hasShown == nullptr)
                return;
            ++count;
            if (hasShown())
                hasShown = nullptr;
        }
        std::function<bool()> hasShown;
        int count = 0;
    } ticks;
    ticks.startTimer(17);
    int most = 0;
    for (int n = 0; n < 3; ++n)
    {
        pump(50);
        ticks.count = 0;
        const auto start = juce::Time::getMillisecondCounterHiRes();
        change(n);
        ticks.hasShown = [&isDone, n] { return isDone(n); };
        while (!isDone(n) && juce::Time::getMillisecondCounterHiRes() - start < 2000)
            pump(2);
        ticks.hasShown = nullptr;
        most = juce::jmax(most, isDone(n) ? ticks.count : 1000);
    }
    return 17.0 * most;
#else
    return lowestTime(change, isDone);
#endif
}

/** The limits for time and processor load are for optimised code. Debug and sanitizer builds are several times slower. */
constexpr double speedLimit(double value)
{
#if JUCE_DEBUG
    return 5 * value;
#else
    return value;
#endif
}

} // namespace polysub::test
