#pragma once

#include "PluginProcessor.h"
#include "FluteParameters.h"

class WaveTableSynthAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit WaveTableSynthAudioProcessorEditor (WaveTableSynthAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class KnobStyle : public juce::LookAndFeel_V4
    {
        void drawRotarySlider (juce::Graphics&, int, int, int, int,
                               float, float, float, juce::Slider&) override;
    };

    struct Knob
    {
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void updatePreset (size_t section);

    KnobStyle knobStyle;
    std::array<std::array<Knob, flute::maxControls>, std::size (flute::sections)> knobs;
    std::array<juce::ComboBox, std::size (flute::sections)> presetSelectors;
    std::array<juce::Rectangle<int>, std::size (flute::sections)> panels;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveTableSynthAudioProcessorEditor)
};
