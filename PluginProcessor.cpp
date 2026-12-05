#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FluteParameters.h"

//==============================================================================
Hackathon_NoWTAudioProcessor::Hackathon_NoWTAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       parameters (*this, nullptr, "parameters", createParameterLayout())
#else
     : parameters (*this, nullptr, "parameters", createParameterLayout())
#endif
{
}

Hackathon_NoWTAudioProcessor::~Hackathon_NoWTAudioProcessor() {}

//==============================================================================
const juce::String Hackathon_NoWTAudioProcessor::getName() const { return JucePlugin_Name; }

bool Hackathon_NoWTAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool Hackathon_NoWTAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool Hackathon_NoWTAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double Hackathon_NoWTAudioProcessor::getTailLengthSeconds() const       { return 0.0; }
int Hackathon_NoWTAudioProcessor::getNumPrograms()                      { return 1; }
int Hackathon_NoWTAudioProcessor::getCurrentProgram()                   { return 0; }
void Hackathon_NoWTAudioProcessor::setCurrentProgram (int)              {}
const juce::String Hackathon_NoWTAudioProcessor::getProgramName (int)   { return {}; }
void Hackathon_NoWTAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void Hackathon_NoWTAudioProcessor::prepareToPlay (double sampleRate, int)
{
    delayBufferLength = juce::jmax (1, (int) (2.0 * sampleRate));
    delayBuffer.setSize (2, delayBufferLength);
    delayBuffer.clear();
    delayReadPosistion = 0;
    delayWritePosistion = 0;
    NoiseGain = 0.0f;

    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

void Hackathon_NoWTAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool Hackathon_NoWTAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

//==============================================================================
void Hackathon_NoWTAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = juce::jmin (buffer.getNumChannels(), delayBuffer.getNumChannels());

    // All knobs run from 0 to 100, so scale them to 0 to 1
    auto read = [this] (const char* id) { return parameters.getRawParameterValue (id)->load() / 100.0f; };

    NoiseGain = read ("pressure") * read ("breath");

    const float delaySeconds = juce::jmap (read ("aperture"), 0.001f, 0.02f);
    const int delaySamples = juce::jlimit (1, delayBufferLength - 1,
                                           (int) (delaySeconds * getSampleRate()));
    delayReadPosistion = (delayWritePosistion - delaySamples + delayBufferLength) % delayBufferLength;

    const float feedback = juce::jmap (read ("decay"), 0.5f, 0.98f);
    auto& random = juce::Random::getSystemRandom();

    for (int i = 0; i < numSamples; ++i)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float noise = NoiseGain * (random.nextFloat() * 2.0f - 1.0f);
            float* delayData = delayBuffer.getWritePointer (ch);
            const float delayed = delayData[delayReadPosistion];

            delayData[delayWritePosistion] = noise * 0.1f + feedback * delayed;
            buffer.setSample (ch, i, delayed);
        }

        if (++delayReadPosistion >= delayBufferLength)  delayReadPosistion = 0;
        if (++delayWritePosistion >= delayBufferLength) delayWritePosistion = 0;
    }

    juce::Reverb::Parameters spaceParams;
    spaceParams.roomSize = read ("roomSize");
    spaceParams.damping  = read ("damping");
    spaceParams.dryLevel = read ("dry");
    spaceParams.wetLevel = read ("wet");
    spaceParams.width    = 1.0f;
    reverb.setParameters (spaceParams);

    if (buffer.getNumChannels() >= 2)
        reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
    else if (buffer.getNumChannels() == 1)
        reverb.processMono (buffer.getWritePointer (0), numSamples);
}

//==============================================================================
bool Hackathon_NoWTAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* Hackathon_NoWTAudioProcessor::createEditor()
{
    return new Hackathon_NoWTAudioProcessorEditor (*this);
}

//==============================================================================
void Hackathon_NoWTAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void Hackathon_NoWTAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout Hackathon_NoWTAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Builds one parameter for every control listed in FluteParameters.h
    for (const auto& section : flute::sections)
    {
        for (std::size_t i = 0; i < section.controlCount; ++i)
        {
            const auto& control = section.controls[i];

            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { control.id, 1 },
                juce::String (section.name) + " " + control.label,
                juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),
                (float) section.presets[0].values[i]));
        }
    }

    return layout;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Hackathon_NoWTAudioProcessor();
}
