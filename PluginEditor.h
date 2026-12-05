#pragma once

#include "PluginProcessor.h"
#include "FluteParameters.h"

class Hackathon_NoWTAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit Hackathon_NoWTAudioProcessorEditor (Hackathon_NoWTAudioProcessor&);
    ~Hackathon_NoWTAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    Hackathon_NoWTAudioProcessor &audioProcessor;
    class ControlStyle : public juce::LookAndFeel_V4
    {
    public:
        juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
        juce::Label* createSliderTextBox (juce::Slider&) override;
        //juce::Font getComboBoxFont (juce::ComboBox&) override;
        //juce::Font getPopupMenuFont() override;
        juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox&, juce::Label&) override;
        //int getPopupMenuBorderSize() override;
        void drawPopupMenuBackground (juce::Graphics&, int, int) override;
        void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool,
                                bool, bool, const juce::String&, const juce::String&,
                                const juce::Drawable*, const juce::Colour*) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int,
                           juce::ComboBox&) override;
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

    ControlStyle controlStyle;
    juce::Image fluteImage;
    std::array<std::array<Knob, flute::maxControls>, std::size (flute::sections)> knobs;
    std::array<juce::ComboBox, std::size (flute::sections)> presetSelectors;
    std::array<juce::Rectangle<int>, std::size (flute::sections)> panels;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Hackathon_NoWTAudioProcessorEditor)
};
