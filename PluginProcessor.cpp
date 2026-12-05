/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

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
  ),parameters(*this, nullptr, "parameters", createParameterLayout())
#endif
{
}

Hackathon_NoWTAudioProcessor::~Hackathon_NoWTAudioProcessor()
{
}

//==============================================================================
const juce::String Hackathon_NoWTAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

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

double Hackathon_NoWTAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int Hackathon_NoWTAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int Hackathon_NoWTAudioProcessor::getCurrentProgram()
{
    return 0;
}

void Hackathon_NoWTAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String Hackathon_NoWTAudioProcessor::getProgramName (int index)
{
    return {};
}

void Hackathon_NoWTAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void Hackathon_NoWTAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
//these lines are from Karplus-strong
    juce::dsp::ProcessSpec spec;
    delayBufferLength = (int)(2.0 * sampleRate);
    if (delayBufferLength < 1) delayBufferLength = 1;
    delayBuffer.setSize(2, delayBufferLength);
    delayBuffer.clear();
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    phaser.prepare (spec);
    phaser.setRate (1.0f);
    phaser.setDepth(1.0f);
    phaser.setCentreFrequency((getSampleRate()*0.5f));
    phaser.setFeedback(0.95f);
    phaser.setMix(0.5f);
}

void Hackathon_NoWTAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool Hackathon_NoWTAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void Hackathon_NoWTAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto numSamples = buffer.getNumSamples();
    auto currentRate = getSampleRate();
    auto numInputChannels  = getTotalNumInputChannels();
    auto numOutputChannels = getTotalNumOutputChannels();
    
    auto blow = parameters.getRawParameterValue("blowParam");//was pluck // Attack
    auto decay = parameters.getRawParameterValue("decayTimeInst"); // decay
    auto delay = parameters.getRawParameterValue("delayTimeInst"); // sustain
    auto width = parameters.getRawParameterValue("widthInst"); // release
    
    auto jawPos = parameters.getRawParameterValue("jawParam");
    auto tgPos = parameters.getRawParameterValue("tgParam");
    auto breathe = parameters.getRawParameterValue("breathe");
    auto angle = parameters.getRawParameterValue("angleParam");
    
    
    if ((blow->load() + jawPos ->load()) > 0.5f){
        NoiseGain = 1.0f;
        //add the blow and jaw pos together to affect the ramp which will be added here
        blow->store(0.0f);
        
    }
    int dela = delay->load() + breathe ->load(); //Added to change the value in the line below and hook into the slider
    delayReadPosistion = (int)(delayWritePosistion - (dela *getSampleRate())+delayBufferLength) % delayBufferLength; //This line clearly delays the sound when the button pluck is pressed (change the 0.05 (currently deca) to see how much by) This line was pulled from other  THIS IS THE LINE TO SCREENSHOT FOR STEP 3

      for (int i = 0; i < numSamples; ++i) {
        for (int j = 0; j < numInputChannels; ++j) {
          float in = 0.0;
          if (NoiseGain > 0.0) in = NoiseGain * 2.0 * ((double)rand() / RAND_MAX) - 1.0; //This is part of the original program before feedback
            float* delayData = delayBuffer.getWritePointer(j); // added
            int deca = decay->load()-angle->load(); //added me to replace the 0.99 below
            delayData[delayWritePosistion] = in + deca * delayData[delayReadPosistion]; // added THIS IS THE FEEDBACK BEING MULTIPLIED BY THE 0.99 or the slider value
            float out = delayData[delayReadPosistion]; //added
            buffer.getWritePointer(j)[i] = out;//changed from in to out to implement delay
            
        }
          if (++delayReadPosistion >= delayBufferLength) delayReadPosistion = 0; //added
          if (++delayWritePosistion >= delayBufferLength) delayWritePosistion = 0; //added
          int widt = width ->load();//Added to add the variable for noise burst in the line below
          if (NoiseGain >= 0.0) NoiseGain = NoiseGain - 1.0 / (0.05 * (float)getSampleRate());
      }
    
    auto pitch = parameters.getRawParameterValue("frequencyParam");
    int hZZ = pitch -> load();
    int percent;
    int addT;
    int finalP;
    int Fq;
    percent = 10 - jawPos -> load();
    addT = (percent * 0.1) * hZZ;
    finalP = hZZ + addT;
    if(finalP < currentRate/2){Fq = finalP;}
    else {Fq = 440;}
    DBG(Fq);
   // phaser.setCentreFrequency(Fq);
    juce::Reverb::Parameters spaceParams;

    auto rS = parameters.getRawParameterValue("roomSize");
    spaceParams.roomSize = rS -> load();
    auto da = parameters.getRawParameterValue("dampingParam");
    spaceParams.damping = da -> load();
    auto wetP = parameters.getRawParameterValue("wetParam");
    spaceParams.wetLevel = wetP -> load();
    auto dryL = parameters.getRawParameterValue("dryParam");
    spaceParams.dryLevel = dryL -> load();
    auto wi = parameters.getRawParameterValue("roomWidthParam");
    spaceParams.width = wi -> load();
    reverb.setParameters(spaceParams);
    
    if(buffer.getNumChannels() >= 2)
        reverb.processStereo(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples());
    else
        reverb.processMono(buffer.getWritePointer(0),buffer.getNumSamples());
    for (int i = numInputChannels; i < numOutputChannels; ++i)
    {
        buffer.clear(i, 0, buffer.getNumSamples());
    }
}


//==============================================================================
bool Hackathon_NoWTAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* Hackathon_NoWTAudioProcessor::createEditor()
{
    return new Hackathon_NoWTAudioProcessorEditor(*this);
}

//==============================================================================
void Hackathon_NoWTAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
}

void Hackathon_NoWTAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Hackathon_NoWTAudioProcessor();
}
juce::AudioProcessorValueTreeState::ParameterLayout Hackathon_NoWTAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;
    
    //These are the max and min values tied to the knobs - these will have to be reset based on paper for the flute
    //sustain
    parameters.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"blowParam", 1},"Blow", 0));
    //realese
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"delayTimeInst", 1},"Delay", 0.0f, 0.99f, 0.5f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"decayTimeInst", 1},"Decay", 0.5f, 0.99f, 0.5f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"widthInst", 1},"Width", 0.0f, 0.02f, 0.5f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"feedback", 1},"Feedback", 0.0f, 10.0f, 0.5f));
    
    
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"roomSizeparam", 1},"rS", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dampingParam", 1},"da", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"wetParam", 1},"wetP", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"dryParam", 1},"dryL", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"roomWidthParam", 1},"wi", 0.0f, 100.0f, 50.0f));
    
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"frequencyParam", 1},"frequencyParam", 0.0f, 1000.0f, 500.0f));
    
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"jawParam", 1},"jawPos", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"tgParam", 1},"tgPos", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"breatheParam", 1},"breathe", 0.0f, 100.0f, 50.0f));
    parameters.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"angleParam", 1},"angle", 0.0f, 100.0f, 50.0f));
    
    return {parameters.begin(),parameters.end()};
}
