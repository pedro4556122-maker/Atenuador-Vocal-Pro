#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "PluginProcessor.h"

class AtenuadorVocalEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AtenuadorVocalEditor(AtenuadorVocalProcessor&);
    ~AtenuadorVocalEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    AtenuadorVocalProcessor& processor;

    struct KnobItem
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::array<KnobItem, 10> knobs;
    float meterReductionDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AtenuadorVocalEditor)
};
