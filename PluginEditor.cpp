#include "PluginEditor.h"

#include <algorithm>

namespace
{
const juce::Colour background { 0xffd5d5d5 };
const juce::Colour panelFill { 0xffffffff };
const juce::Colour ink { 0xff262626 };
const juce::Colour outline { 0xff777777 };
}

WaveTableSynthAudioProcessorEditor::WaveTableSynthAudioProcessorEditor (
    WaveTableSynthAudioProcessor& processor)
    : AudioProcessorEditor (&processor)
{
    for (size_t section = 0; section < knobs.size(); ++section)
    {
        const auto& group = flute::sections[section];
        for (size_t index = 0; index < group.controlCount; ++index)
        {
            auto& knob = knobs[section][index];
            const auto& definition = group.controls[index];
            knob.label.setText (definition.label, juce::dontSendNotification);
            knob.label.setJustificationType (juce::Justification::centred);
            knob.label.setFont (juce::FontOptions (12.0f));
            knob.label.setColour (juce::Label::textColourId, ink);
            addAndMakeVisible (knob.label);

            knob.slider.setLookAndFeel (&knobStyle);
            knob.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 43, 20);
            knob.slider.setColour (juce::Slider::textBoxTextColourId, ink);
            knob.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            knob.slider.setColour (juce::Slider::textBoxBackgroundColourId, panelFill);
            knob.slider.setTitle (juce::String (flute::sections[section].name) + " " + definition.label);
            knob.slider.setWantsKeyboardFocus (true);
            addAndMakeVisible (knob.slider);

            knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                processor.parameters, definition.id, knob.slider);
            knob.slider.onValueChange = [this, section] { updatePreset (section); };
        }

        auto& selector = presetSelectors[section];
        selector.setTitle (juce::String (group.name) + " preset");
        selector.setColour (juce::ComboBox::backgroundColourId, panelFill);
        selector.setColour (juce::ComboBox::textColourId, ink);
        selector.setColour (juce::ComboBox::arrowColourId, outline);
        selector.setColour (juce::ComboBox::outlineColourId, background);
        for (size_t preset = 0; preset < group.presets.size(); ++preset)
            selector.addItem (group.presets[preset].name, static_cast<int> (preset + 1));
        selector.setTextWhenNothingSelected ("Custom");
        addAndMakeVisible (selector);
        selector.onChange = [this, section, &processor]
        {
            const auto id = presetSelectors[section].getSelectedId();
            if (id == 0)
                return;

            const auto& definition = flute::sections[section];
            const auto& values = definition.presets[static_cast<size_t> (id - 1)].values;
            for (size_t index = 0; index < definition.controlCount; ++index)
            {
                auto& parameter = *processor.parameters.getParameter (definition.controls[index].id);
                const auto value = parameter.convertTo0to1 (static_cast<float> (values[index]));
                if (parameter.getValue() != value)
                {
                    parameter.beginChangeGesture();
                    parameter.setValueNotifyingHost (value);
                    parameter.endChangeGesture();
                }
            }
        };
        updatePreset (section);
    }

    setSize (860, 282);
}

void WaveTableSynthAudioProcessorEditor::updatePreset (size_t section)
{
    const auto& group = flute::sections[section];
    int selected = 0;
    for (size_t preset = 0; preset < group.presets.size(); ++preset)
    {
        const auto& values = group.presets[preset].values;
        const auto first = knobs[section].begin();
        if (std::equal (first, first + group.controlCount, values.begin(),
                        [] (const Knob& knob, int value) { return knob.slider.getValue() == value; }))
        {
            selected = static_cast<int> (preset + 1);
            break;
        }
    }
    presetSelectors[section].setSelectedId (selected, juce::dontSendNotification);
}

void WaveTableSynthAudioProcessorEditor::paint (juce::Graphics& graphics)
{
    graphics.fillAll (background);
    graphics.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    for (size_t section = 0; section < panels.size(); ++section)
    {
        const auto panel = panels[section];
        graphics.setColour (panelFill);
        graphics.fillRoundedRectangle (panel.toFloat(), 8.0f);
        graphics.setColour (ink);
        graphics.drawText (flute::sections[section].name,
                           panel.reduced (14, 0).withHeight (34), juce::Justification::centredLeft);
    }
}

void WaveTableSynthAudioProcessorEditor::resized()
{
    auto row = getLocalBounds().reduced (12);
    constexpr int gap = 8;
    const auto panelWidth = (row.getWidth() - 2 * gap) / 3;
    for (size_t section = 0; section < panels.size(); ++section)
    {
        auto panel = row.removeFromLeft (panelWidth);
        row.removeFromLeft (gap);
        panels[section] = panel;

        auto controls = panel.reduced (14, 0).withTrimmedTop (36);
        presetSelectors[section].setBounds (controls.removeFromTop (32));
        controls.removeFromTop (10);

        const auto count = flute::sections[section].controlCount;
        const auto columns = (count + 1) / 2;
        const auto knobWidth = controls.getWidth() / static_cast<int> (columns);
        for (size_t index = 0; index < count; ++index)
        {
            auto slot = juce::Rectangle<int> (
                controls.getX() + static_cast<int> (index % columns) * knobWidth,
                controls.getY() + static_cast<int> (index / columns) * 86, knobWidth, 86);
            knobs[section][index].label.setBounds (slot.removeFromBottom (16));
            knobs[section][index].slider.setBounds (slot);
        }
    }
}

void WaveTableSynthAudioProcessorEditor::KnobStyle::drawRotarySlider (
    juce::Graphics& graphics, int x, int y, int width, int height,
    float position, float start, float end, juce::Slider& slider)
{
    const auto centre = juce::Rectangle<float> (x, y, width, height).getCentre();
    const auto face = juce::Rectangle<float> (46.0f, 46.0f).withCentre (centre);
    graphics.setColour (juce::Colours::white);
    graphics.fillEllipse (face);
    graphics.setColour (slider.hasKeyboardFocus (true) ? ink : outline);
    graphics.drawEllipse (face, 1.0f);

    const juce::PathStrokeType stroke (1.8f, juce::PathStrokeType::curved,
                                       juce::PathStrokeType::rounded);
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, 18.0f, 18.0f, 0.0f, start, end, true);
    graphics.setColour (background);
    graphics.strokePath (track, stroke);

    const auto angle = juce::jmap (position, start, end);
    juce::Path indicator;
    indicator.addCentredArc (centre.x, centre.y, 18.0f, 18.0f, 0.0f,
                             start, angle, true);
    graphics.setColour (ink);
    graphics.strokePath (indicator, stroke);
    const auto direction = juce::Point<float> (std::sin (angle), -std::cos (angle));
    graphics.drawLine ({ centre + direction * 7.0f, centre + direction * 12.0f }, 1.5f);
}
