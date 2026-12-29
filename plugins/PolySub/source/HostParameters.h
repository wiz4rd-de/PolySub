#pragma once

// The host parameters (§4.1, "Host side"). They are generated from the parameter table; the values
// themselves live in one ParameterStore that the audio thread, the host and the interface share.

#include "Format.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <bit>
#include <cstdint>

/** UTF-8 text of the engine library as a JUCE string. */
inline juce::String toJuce(const std::string& s)
{
    return juce::String::fromUTF8(s.data(), static_cast<int>(s.size()));
}

/** A set of parameter indices that several threads fill and one thread empties, without locks. */
class AtomicIndexSet
{
public:
    void add(int index) noexcept
    {
        const auto i = static_cast<unsigned>(index);
        words[i / 64].fetch_or(std::uint64_t { 1 } << (i % 64), std::memory_order_release);
    }
    void clear() noexcept
    {
        for (auto& w : words)
            w.store(0);
    }
    /** Empties the set and calls f(index) for everything that was in it. */
    template <typename F>
    void takeAll(F&& f)
    {
        for (size_t w = 0; w < words.size(); ++w)
            for (auto bits = words[w].load(std::memory_order_relaxed) == 0 ? 0 : words[w].exchange(0, std::memory_order_acquire);
                 bits != 0; bits &= bits - 1)
                f(static_cast<int>(64 * w) + std::countr_zero(bits));
    }

private:
    std::array<std::atomic<std::uint64_t>, static_cast<size_t>(polysub::numParams) / 64 + 1> words {};
};

class ParameterStore final : public polysub::PositionSource
{
public:
    ParameterStore()
    {
        for (int i = 0; i < polysub::numParams; ++i)
            values[static_cast<size_t>(i)].store(
                static_cast<float>(polysub::paramInfo(i).hosted(polysub::paramInfo(i).defaultPosition)));
    }

    double position(int index) const override { return static_cast<double>(raw(index)); }
    float raw(int index) const noexcept { return values[static_cast<size_t>(index)].load(std::memory_order_relaxed); }

    /** From the host, the interface or the loader: the engine gets the value with the next block. */
    void set(int index, float position) noexcept
    {
        if (store(index, position) && !isLoading())
        {
            forEngine.add(index);
            changeCount.fetch_add(1, std::memory_order_relaxed);
        }
    }
    /** From a MIDI controller on the audio thread: the engine has the value already. */
    void setByEngine(int index, double position) noexcept
    {
        if (store(index, static_cast<float>(position)))
        {
            changeCount.fetch_add(1, std::memory_order_relaxed);
            forHost.add(index);
        }
    }

    AtomicIndexSet forEngine; ///< changed values the engine does not know yet
    AtomicIndexSet forHost;   ///< changed values the host has not been told about yet

    /** Counts changes that do not come from loading a patch (R-U8). */
    std::uint32_t changes() const noexcept { return changeCount.load(std::memory_order_relaxed); }
    /** Counts every change, for the interface. */
    std::uint32_t version() const noexcept { return versionCount.load(std::memory_order_relaxed); }

    /** While one exists, changes made by this thread belong to a patch that is being loaded. The
        engine gets them as one block, not one by one. */
    class ScopedLoad
    {
    public:
        ScopedLoad() : previous(loadingFlag()) { loadingFlag() = true; }
        ~ScopedLoad() { loadingFlag() = previous; }
        ScopedLoad(const ScopedLoad&) = delete;
        ScopedLoad& operator=(const ScopedLoad&) = delete;

    private:
        bool previous;
    };

private:
    static bool& loadingFlag()
    {
        static thread_local bool flag = false;
        return flag;
    }
    static bool isLoading() { return loadingFlag(); }

    bool store(int index, float position) noexcept
    {
        const auto hosted = static_cast<float>(polysub::paramInfo(index).hosted(static_cast<double>(position)));
        if (juce::exactlyEqual(values[static_cast<size_t>(index)].exchange(hosted, std::memory_order_relaxed), hosted))
            return false;
        versionCount.fetch_add(1, std::memory_order_relaxed);
        return true;
    }

    std::array<std::atomic<float>, static_cast<size_t>(polysub::numParams)> values {};
    std::atomic<std::uint32_t> changeCount { 0 }, versionCount { 0 };
};

class HostParameter final : public juce::RangedAudioParameter
{
public:
    HostParameter(int number, ParameterStore& parameterStore)
        : RangedAudioParameter(juce::ParameterID { toJuce(polysub::paramInfo(number).id), polysub::versionHint(number) }, hostName(number)),
          index(number),
          info(polysub::paramInfo(number)),
          store(parameterStore),
          range(info.isDiscrete() ? juce::NormalisableRange<float>(0.0f, static_cast<float>(info.numSteps() - 1), 1.0f)
                                  : juce::NormalisableRange<float>(0.0f, 1.0f))
    {
    }

    /** With the layer, because the host shows all parameters in one list. */
    static juce::String hostName(int number)
    {
        const int layer = polysub::layerOf(number);
        return (layer == 0 ? "A " : (layer == 1 ? "B " : "")) + toJuce(polysub::paramInfo(number).name);
    }

    float getValue() const override { return store.raw(index); }
    void setValue(float newValue) override { store.set(index, newValue); }
    float getDefaultValue() const override { return static_cast<float>(info.hosted(info.defaultPosition)); }
    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }

    int getNumSteps() const override
    {
        return info.isDiscrete() ? info.numSteps() : juce::AudioProcessor::getDefaultNumParameterSteps();
    }
    bool isDiscrete() const override { return info.isDiscrete(); }
    bool isBoolean() const override { return info.law == polysub::Law::Switch; }

    juce::String getText(float position, int maximumLength) const override
    {
        const auto text = toJuce(polysub::valueText(index, static_cast<double>(position), store));
        return maximumLength > 0 ? text.substring(0, maximumLength) : text;
    }
    float getValueForText(const juce::String& text) const override
    {
        const auto x = polysub::parseValue(index, text.toStdString(), store);
        return x ? static_cast<float>(info.hosted(*x)) : getValue();
    }

    const int index;

private:
    const polysub::ParamInfo& info;
    ParameterStore& store;
    juce::NormalisableRange<float> range;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HostParameter)
};
