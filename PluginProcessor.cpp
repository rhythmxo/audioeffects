#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
A3AudioProcessor::A3AudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    ), apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
#endif
{
    lfoLeft.initialise([](float x) { return std::sin(x); }, 128);
    lfoRight.initialise([](float x) { return std::sin(x); }, 128);
}

A3AudioProcessor::~A3AudioProcessor()
{
}

//==============================================================================
const juce::String A3AudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool A3AudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool A3AudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool A3AudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double A3AudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int A3AudioProcessor::getNumPrograms()
{
    return 1;
}

int A3AudioProcessor::getCurrentProgram()
{
    return 0;
}

void A3AudioProcessor::setCurrentProgram(int index)
{
}

const juce::String A3AudioProcessor::getProgramName(int index)
{
    return {};
}

void A3AudioProcessor::changeProgramName(int index, const juce::String& newName)
{
}

//==============================================================================
void A3AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    this->sampleRate = sampleRate;
    
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    juceReverb.reset();
    
    juceChorus.reset();
    juceChorus.prepare(spec);
    
    irConvolution.reset();
    irConvolution.prepare(spec);
    
    constructedConvolution.reset();
    constructedConvolution.prepare(spec);
    
   
    size_t maxDelay = static_cast<size_t>(sampleRate * 0.05);
    delayLineLeft.resize(maxDelay);
    delayLineRight.resize(maxDelay);
    delayLineLeft.clear();
    delayLineRight.clear();
    
    lfoLeft.prepare(spec);
    lfoRight.prepare(spec);
    
    updateEffects();
}

void A3AudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool A3AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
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

void A3AudioProcessor::updateEffects()
{
    int effectType = *apvts.getRawParameterValue("EFFECTTYPE");
    
    // task1 reverb
    if (effectType == 1)
    {
        juce::Reverb::Parameters params;
        params.roomSize = *apvts.getRawParameterValue("ROOMSIZE");
        params.damping = *apvts.getRawParameterValue("DAMPING");
        params.wetLevel = *apvts.getRawParameterValue("WETLEVEL");
        params.dryLevel = *apvts.getRawParameterValue("DRYLEVEL");
        params.width = *apvts.getRawParameterValue("WIDTH");
        juceReverb.setParameters(params);
    }
    // task2chorus
    else if (effectType == 2)
    {
        juceChorus.setRate(*apvts.getRawParameterValue("CHORUSRATE"));
        juceChorus.setDepth(*apvts.getRawParameterValue("CHORUSDEPTH"));
        juceChorus.setCentreDelay(*apvts.getRawParameterValue("CHORUSDELAY"));
        juceChorus.setFeedback(*apvts.getRawParameterValue("CHORUSFEEDBACK"));
        juceChorus.setMix(*apvts.getRawParameterValue("CHORUSMIX"));
    }
    // task4 chorus
    else if (effectType == 5)
    {
        float rate = *apvts.getRawParameterValue("CHORUSRATE");
        if (rate != previousRate)
        {
            lfoLeft.setFrequency(rate);
            lfoRight.setFrequency(rate * 1.15f); // More noticeable offset for stereo
            previousRate = rate;
        }
    }
}

void A3AudioProcessor::loadImpulseResponse(const juce::String& filenameOrPath)
{
    juce::File irFile;
    
   
    juce::File testFile(filenameOrPath);
    if (testFile.existsAsFile())
    {
        irFile = testFile;
    }
    else
    {
       
        auto desktop = juce::File::getSpecialLocation(juce::File::userDesktopDirectory);
        auto resourcesDir = desktop.getChildFile("Resources");
        irFile = resourcesDir.getChildFile(filenameOrPath);
    }
    
    if (irFile.existsAsFile())
    {
        irConvolution.loadImpulseResponse(irFile,
            juce::dsp::Convolution::Stereo::yes,
            juce::dsp::Convolution::Trim::no,
            0);
        DBG("Successfully loaded IR: " + irFile.getFullPathName());
    }
    else
    {
        DBG("Failed to load impulse response: " + irFile.getFullPathName());
    }
}

void A3AudioProcessor::constructImpulseResponse(float lengthInSeconds)
{
    
    if (std::abs(lengthInSeconds - previousIRLength) < 0.01f)
        return;
    
    previousIRLength = lengthInSeconds;
    
    int numSamples = static_cast<int>(sampleRate * lengthInSeconds);
    if (numSamples < 1) numSamples = 1;
    
    constructedIR.setSize(2, numSamples);
    
    juce::Random random;
    
    for (int channel = 0; channel < 2; ++channel)
    {
        auto* channelData = constructedIR.getWritePointer(channel);
        
        for (int i = 0; i < numSamples; ++i)
        {
            float t = static_cast<float>(i) / numSamples;
            float decay = std::exp(-5.0f * t); // Exponential decay
            float randomness = random.nextFloat() * 2.0f - 1.0f; // -1 to 1
            channelData[i] = decay * randomness * 0.3f;
        }
    }
    
    constructedConvolution.loadImpulseResponse(std::move(constructedIR),
        sampleRate,
        juce::dsp::Convolution::Stereo::yes,
        juce::dsp::Convolution::Trim::no,
        juce::dsp::Convolution::Normalise::yes);
}

void A3AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    updateEffects();

    int effectType = *apvts.getRawParameterValue("EFFECTTYPE");
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    // task1 reverb
    if (effectType == 1)
    {
        juceReverb.process(context);
    }
    //  task1 chorus
    else if (effectType == 2)
    {
        juceChorus.process(context);
    }
    //  task2
    else if (effectType == 3)
    {
        irConvolution.process(context);
    }
    // task3
    else if (effectType == 4)
    {
        constructedConvolution.process(context);
    }
    // task4
    else if (effectType == 5)
    {
        float rate = *apvts.getRawParameterValue("CHORUSRATE");
        float depth = *apvts.getRawParameterValue("CHORUSDEPTH");
        float centreDelay = *apvts.getRawParameterValue("CHORUSDELAY");
        float feedback = *apvts.getRawParameterValue("CHORUSFEEDBACK");
        float mix = *apvts.getRawParameterValue("CHORUSMIX");
        bool stereo = *apvts.getRawParameterValue("CHORUSSTEREO") > 0.5f;
        
        int numSamples = buffer.getNumSamples();
        int numChannels = buffer.getNumChannels();
        
        float centreDelaySamplesLeft = centreDelay * static_cast<float>(sampleRate) / 1000.0f;
      
        float centreDelaySamplesRight = stereo ? centreDelaySamplesLeft * 1.2f : centreDelaySamplesLeft;
        
        for (int channel = 0; channel < juce::jmin(numChannels, 2); ++channel)
        {
            auto* channelData = buffer.getWritePointer(channel);
            auto& delayLine = (channel == 0) ? delayLineLeft : delayLineRight;
            auto& lfo = (channel == 0) ? lfoLeft : lfoRight;
            
            float centreDelaySamples = (channel == 0) ? centreDelaySamplesLeft : centreDelaySamplesRight;
            float depthSamples = depth * centreDelaySamples;
            
            if (stereo && channel == 1)
                depthSamples *= 1.3f;
            
            for (int i = 0; i < numSamples; ++i)
            {
                float input = channelData[i];
                
              
                float lfoValue = lfo.processSample(0.0f);
                
                
                float delaySamples = centreDelaySamples + (lfoValue * depthSamples);
                delaySamples = juce::jlimit(1.0f, static_cast<float>(delayLine.size() - 1), delaySamples);
                
               
                int delayInt = static_cast<int>(delaySamples);
                float frac = delaySamples - delayInt;
                float delayed1 = delayLine.get(delayInt);
                float delayed2 = delayLine.get(juce::jmin(delayInt + 1, static_cast<int>(delayLine.size()) - 1));
                float delayedSample = delayed1 + frac * (delayed2 - delayed1);
                
                
                delayLine.push(input + feedback * delayedSample);
                
         
                channelData[i] = (1.0f - mix) * input + mix * delayedSample;
            }
        }
    }
}

//==============================================================================
bool A3AudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* A3AudioProcessor::createEditor()
{
    return new A3AudioProcessorEditor(*this);
}

//==============================================================================
void A3AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void A3AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    
    if (xmlState.get() != nullptr)
    {
        if (xmlState->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new A3AudioProcessor();
}

juce::AudioProcessorValueTreeState::ParameterLayout A3AudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterInt>("EFFECTTYPE", "Effect Type", 1, 5, 1));
    
  
    layout.add(std::make_unique<juce::AudioParameterFloat>("ROOMSIZE", "Room Size", 0.0f, 1.0f, 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("DAMPING", "Damping", 0.0f, 1.0f, 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("WETLEVEL", "Wet Level", 0.0f, 1.0f, 0.33f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("DRYLEVEL", "Dry Level", 0.0f, 1.0f, 0.4f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("WIDTH", "Width", 0.0f, 1.0f, 1.0f));
    

    layout.add(std::make_unique<juce::AudioParameterFloat>("CHORUSRATE", "Chorus Rate", 0.0f, 10.0f, 1.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("CHORUSDEPTH", "Chorus Depth", 0.0f, 1.0f, 0.25f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("CHORUSDELAY", "Chorus Delay", 1.0f, 100.0f, 7.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("CHORUSFEEDBACK", "Chorus Feedback", -1.0f, 1.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("CHORUSMIX", "Chorus Mix", 0.0f, 1.0f, 0.5f));
    layout.add(std::make_unique<juce::AudioParameterBool>("CHORUSSTEREO", "Chorus Stereo", false));
    
    layout.add(std::make_unique<juce::AudioParameterInt>("IRTYPE", "IR Type", 1, 5, 1));
    
 
    layout.add(std::make_unique<juce::AudioParameterFloat>("IRLENGTH", "IR Length", 0.0f, 6.0f, 2.0f));

    return layout;
}
