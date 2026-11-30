#pragma once
#include "PluginProcessor.h"

class MBKEditor : public juce::AudioProcessorEditor
{
public:
    explicit MBKEditor (MBKProcessor&);
    ~MBKEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void addKnob (const juce::String& id, const juce::String& text);

    MBKProcessor& proc;
    std::vector<std::unique_ptr<Knob>> knobs;
    juce::MidiKeyboardComponent keyboard;
    juce::Image logo;

    static constexpr int cols = 7;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MBKEditor)
};
