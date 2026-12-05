#include "PluginEditor.h"
//#include "MusicHack26Assets.h"

#include <algorithm>

namespace
{
const juce::Colour border { 0xffd5d5d5 };
const juce::Colour panelFill { 0xffffffff };
const juce::Colour ink { 0xff222222 };
const juce::Colour muted { 0xff707070 };
constexpr int stageHeight = 240;
constexpr int dialHeight = 48;
constexpr int valueHeight = 17;
constexpr int focusPadding = 4;
constexpr int menuRowHeight = 24;
const juce::Colour menuSurface { 0xfff7f7f7 };
const juce::Colour menuHighlight { 0xff9bc7fa };

int customPresetId (const flute::Section& section)
{
    return static_cast<int> (section.presets.size()) + 1;
}

enum FontWeight { regular, medium, semibold };
juce::Font controlFont { juce::FontOptions(juce::Font::getSystemUIFontName(),12.0f,juce::Font::plain).withPointHeight(12.0f)};
/*
juce::Font controlFont (float cssSize, FontWeight weight = regular)
{
   static const std::array inter {
        juce::Typeface::createSystemTypefaceFor (MusicHack26Assets::Inter_18ptRegular_ttf,
                                                 MusicHack26Assets::Inter_18ptRegular_ttfSize),
        juce::Typeface::createSystemTypefaceFor (MusicHack26Assets::Inter_18ptMedium_ttf,
                                                 MusicHack26Assets::Inter_18ptMedium_ttfSize),
        juce::Typeface::createSystemTypefaceFor (MusicHack26Assets::Inter_18ptSemiBold_ttf,
                                                 MusicHack26Assets::Inter_18ptSemiBold_ttfSize)
    };
    jassert (inter[weight] != nullptr);
    return juce::Font { juce::FontOptions (inter[weight]).withPointHeight (cssSize) };
}
*/
}

Hackathon_NoWTAudioProcessorEditor::Hackathon_NoWTAudioProcessorEditor (
    Hackathon_NoWTAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      fluteImage (juce::ImageCache::getFromMemory (BinaryData::flute_jpg, BinaryData::flute_jpgSize))
{
    for (size_t section = 0; section < knobs.size(); ++section)
    {
        const auto& group = flute::sections[section];
        for (size_t index = 0; index < group.controlCount; ++index)
        {
            auto& knob = knobs[section][index];
            const auto& definition = group.controls[index];
            knob.label.setText (definition.label, juce::dontSendNotification);
            const bool isSpace = group.controlCount == flute::maxControls;
            const auto labelFont = controlFont;
            knob.label.setJustificationType (juce::Justification::centredLeft);
            knob.label.setFont (labelFont);
            knob.label.setBorderSize ({});
            knob.label.setInterceptsMouseClicks (false, false);
            knob.label.setColour (juce::Label::textColourId, ink);
            addAndMakeVisible (knob.label);

            knob.slider.getProperties().set ("labelWidth",
                juce::GlyphArrangement::getStringWidthInt (labelFont, definition.label));
            knob.slider.getProperties().set ("valueFontSize", isSpace ? 11 : 12);
            knob.slider.getProperties().set ("valueGap", isSpace ? 2 : 4);
            knob.slider.setLookAndFeel (&controlStyle);
            knob.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, isSpace ? 20 : 24, valueHeight);
            knob.slider.setColour (juce::Slider::textBoxTextColourId, muted);
            knob.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            knob.slider.setColour (juce::Slider::textBoxBackgroundColourId, panelFill);
            knob.slider.setTitle (juce::String (flute::sections[section].name) + " " + definition.label);
            knob.slider.setWantsKeyboardFocus (true);
            knob.slider.setMouseDragSensitivity (154);
            knob.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                             juce::MathConstants<float>::pi * 2.75f, true);
            addAndMakeVisible (knob.slider);

            knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                processor.parameters, definition.id, knob.slider);
            knob.slider.onValueChange = [this, section] { updatePreset (section); };
        }

        auto& selector = presetSelectors[section];
        selector.setLookAndFeel (&controlStyle);
        selector.setTitle (juce::String (group.name) + " preset");
        selector.setColour (juce::ComboBox::backgroundColourId, panelFill);
        selector.setColour (juce::ComboBox::textColourId, ink);
        selector.setColour (juce::ComboBox::arrowColourId, muted);
        selector.setColour (juce::ComboBox::outlineColourId, border);
        for (size_t preset = 0; preset < group.presets.size(); ++preset)
            selector.addItem (group.presets[preset].name, static_cast<int> (preset + 1));
        selector.addItem ("Custom", customPresetId (group));
        addAndMakeVisible (selector);
        selector.onChange = [this, section, &processor]
        {
            const auto id = presetSelectors[section].getSelectedId();
            const auto& definition = flute::sections[section];
            if (id == 0 || id == customPresetId (definition))
                return;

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

    setSize (960, stageHeight + 276);
}

void Hackathon_NoWTAudioProcessorEditor::updatePreset (size_t section)
{
    const auto& group = flute::sections[section];
    int selected = customPresetId (group);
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

void Hackathon_NoWTAudioProcessorEditor::paint (juce::Graphics& graphics)
{
    graphics.fillAll (panelFill);
    const auto stage = getLocalBounds().reduced (1).removeFromTop (stageHeight);
    graphics.drawImage (fluteImage, stage.toFloat(), juce::RectanglePlacement::centred);
    graphics.setColour (border);
    graphics.drawHorizontalLine (stage.getBottom(), 1.0f, static_cast<float> (getWidth() - 1));
    graphics.drawRect (getLocalBounds());

    for (size_t section = 0; section < panels.size(); ++section)
    {
        const auto panel = panels[section];
        if (section > 0)
        {
            graphics.setColour (border);
            graphics.drawVerticalLine (panel.getX(), static_cast<float> (panel.getY()),
                                       static_cast<float> (panel.getBottom()));
        }
        graphics.setFont (controlFont);
        graphics.setColour (ink);
        graphics.drawText (flute::sections[section].name,
                           panel.reduced (20, 20).withHeight (20), juce::Justification::centredLeft);
    }
}

void Hackathon_NoWTAudioProcessorEditor::resized()
{
    auto row = getLocalBounds().reduced (1).withTrimmedTop (stageHeight);
    for (size_t section = 0; section < panels.size(); ++section)
    {
        auto panel = row.removeFromLeft (row.getWidth() / static_cast<int> (panels.size() - section));
        panels[section] = panel;

        auto controls = panel.reduced (20, 0).withTrimmedTop (48);
        presetSelectors[section].setBounds (controls.removeFromTop (32).expanded (focusPadding));
        controls.removeFromTop (24);

        const auto count = flute::sections[section].controlCount;
        const int columns = count == flute::maxControls ? 3 : 2;
        constexpr int columnGap = 12;
        const auto knobWidth = (controls.getWidth() - (columns - 1) * columnGap) / columns;
        constexpr int knobHeight = dialHeight + 2 + valueHeight;

        for (size_t index = 0; index < count; ++index)
        {
            const auto column = static_cast<int> (index % columns);
            const auto line = static_cast<int> (index / columns);
            const auto rowCount = std::min (columns, static_cast<int> (count) - line * columns);
            const auto rowWidth = rowCount * knobWidth + (rowCount - 1) * columnGap;
            const auto rowStart = controls.getX() + (controls.getWidth() - rowWidth) / 2;
            const auto slot = juce::Rectangle<int> (
                rowStart + column * (knobWidth + columnGap),
                controls.getY() + line * (knobHeight + 16), knobWidth, knobHeight);
            auto& knob = knobs[section][index];
            knob.slider.setBounds (slot);

            const auto layout = controlStyle.getSliderLayout (knob.slider);
            const auto labelWidth = static_cast<int> (knob.slider.getProperties()["labelWidth"]);
            const auto valueGap = static_cast<int> (knob.slider.getProperties()["valueGap"]);
            knob.label.setBounds (slot.getX() + layout.textBoxBounds.getX() - valueGap - labelWidth,
                                  slot.getY() + layout.textBoxBounds.getY(), labelWidth, valueHeight);
        }
    }
}

juce::Slider::SliderLayout Hackathon_NoWTAudioProcessorEditor::ControlStyle::getSliderLayout (
    juce::Slider& slider)
{
    const auto labelWidth = static_cast<int> (slider.getProperties()["labelWidth"]);
    const auto gap = static_cast<int> (slider.getProperties()["valueGap"]);
    const auto valueWidth = slider.getTextBoxWidth();
    const auto start = (slider.getWidth() - labelWidth - gap - valueWidth) / 2;
    return { { 0, 0, slider.getWidth(), dialHeight },
             { start + labelWidth + gap, dialHeight + 2, valueWidth, valueHeight } };
}

juce::Label* Hackathon_NoWTAudioProcessorEditor::ControlStyle::createSliderTextBox (juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox (slider);
    label->setFont (controlFont);
    label->setBorderSize ({});
    return label;
}
/*
juce::Font Hackathon_NoWTAudioProcessorEditor::ControlStyle::getComboBoxFont (juce::ComboBox&)
{
    return controlFont (12.0f);
}

juce::Font Hackathon_NoWTAudioProcessorEditor::ControlStyle::getPopupMenuFont()
{
    return controlFont (12.0f);
}
*/
juce::PopupMenu::Options Hackathon_NoWTAudioProcessorEditor::ControlStyle::getOptionsForComboBoxPopupMenu (
    juce::ComboBox& box, juce::Label&)
{
    const auto target = box.getScreenBounds().reduced (focusPadding);
    return juce::PopupMenu::Options().withTargetComponent (&box)
                                   .withTargetScreenArea (target)
                                   .withMinimumWidth (target.getWidth())
                                   .withMaximumNumColumns (1)
                                   .withStandardItemHeight (menuRowHeight)
                                   .withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::downwards);
}

/*int Hackathon_NoWTAudioProcessorEditor::ControlStyle::getPopupMenuBorderSize()
{
    return 1;
}*/

void Hackathon_NoWTAudioProcessorEditor::ControlStyle::drawPopupMenuBackground (
    juce::Graphics& graphics, int width, int height)
{
    graphics.fillAll (menuSurface);
    graphics.setColour (ink);
    graphics.drawRect (0, 0, width, height);
}

void Hackathon_NoWTAudioProcessorEditor::ControlStyle::drawPopupMenuItem (
    juce::Graphics& graphics, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
    bool isHighlighted, bool, bool, const juce::String& text, const juce::String&,
    const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
        return;

    if (isHighlighted && isActive)
    {
        graphics.setColour (menuHighlight);
        graphics.fillRect (area);
    }

    graphics.setColour (isActive ? ink : muted);
    graphics.setFont (controlFont);
    graphics.drawText (text, area.withTrimmedLeft (12).withTrimmedRight (12),
                       juce::Justification::centredLeft);
}

void Hackathon_NoWTAudioProcessorEditor::ControlStyle::positionComboBoxText (
    juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (box.getLocalBounds().reduced (focusPadding).withTrimmedLeft (12).withTrimmedRight (32));
    label.setBorderSize ({});
    label.setFont (controlFont);
}

void Hackathon_NoWTAudioProcessorEditor::ControlStyle::drawComboBox (
    juce::Graphics& graphics, int width, int height, bool down, int, int, int, int, juce::ComboBox& box)
{
    const auto outer = juce::Rectangle<float> (0.0f, 0.0f, width, height);
    const auto bounds = outer.reduced (focusPadding + 0.5f);
    const auto opened = down || box.isPopupActive();
    const auto focused = opened || box.hasKeyboardFocus (true);
    graphics.setColour (opened || box.isMouseOver (true) ? menuSurface : panelFill);
    graphics.fillRoundedRectangle (bounds, 4.0f);
    graphics.setColour (focused ? muted : border);
    graphics.drawRoundedRectangle (bounds, 4.0f, 1.0f);
    if (focused)
    {
        graphics.setColour (ink);
        graphics.drawRoundedRectangle (outer.reduced (1.0f), 7.0f, 2.0f);
    }

    const auto x = bounds.getRight() - 18.0f;
    const auto y = height * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (x - 3.5f, y - 1.75f);
    arrow.lineTo (x, y + 1.75f);
    arrow.lineTo (x + 3.5f, y - 1.75f);
    graphics.setColour (opened ? juce::Colour (0xffb5b5b5) : muted);
    graphics.strokePath (arrow, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
}

void Hackathon_NoWTAudioProcessorEditor::ControlStyle::drawRotarySlider (
    juce::Graphics& graphics, int x, int y, int width, int height,
    float position, float start, float end, juce::Slider& slider)
{
    const auto centre = juce::Rectangle<float> (x, y, width, height).getCentre();
    const auto face = juce::Rectangle<float> (39.3f, 39.3f).withCentre (centre);
    graphics.setColour (ink.withAlpha (0.06f));
    graphics.fillEllipse (face);
    graphics.setColour (slider.hasKeyboardFocus (true) ? ink : ink.withAlpha (0.4f));
    graphics.drawEllipse (face, 1.0f);

    const juce::PathStrokeType stroke (1.8f, juce::PathStrokeType::curved,
                                       juce::PathStrokeType::rounded);
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, 16.7f, 16.7f, 0.0f, start, end, true);
    graphics.setColour (ink.withAlpha (0.15f));
    graphics.strokePath (track, stroke);

    const auto angle = juce::jmap (position, start, end);
    juce::Path indicator;
    indicator.addCentredArc (centre.x, centre.y, 16.7f, 16.7f, 0.0f,
                             start, angle, true);
    graphics.setColour (ink);
    graphics.strokePath (indicator, stroke);
    const auto direction = juce::Point<float> (std::sin (angle), -std::cos (angle));
    graphics.drawLine ({ centre + direction * 7.0f, centre + direction * 12.0f }, 1.5f);
}
