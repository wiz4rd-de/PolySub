#pragma once
#include "PluginProcessor.h"
class PolySubEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PolySubEditor(PolySubAudioProcessor& p) : AudioProcessorEditor(p) { setSize(1280, 800); }
};
