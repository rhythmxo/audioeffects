#pragma once

#include <JuceHeader.h>

//==============================================================================
// custom delay line for chorus (from tutorial)
template <typename Type>
class DelayLine
{
public:
    void clear() noexcept
    {
        std::fill(rawData.begin(), rawData.end(), Type(0));
    }

    size_t size() const noexcept
    {
        return rawData.size();
    }

    void resize(size_t newValue)
    {
        rawData.resize(newValue);
        leastRecentIndex = 0;
    }

    Type back() const noexcept
    {
        return rawData[leastRecentIndex];
    }

    Type get(size_t delayInSamples) const noexcept
    {
        jassert(delayInSamples >= 0 && delayInSamples < size());
        return rawData[(leastRecentIndex + 1 + delayInSamples) % size()];
    }

    void set(size_t delayInSamples, Type newValue) noexcept
    {
        jassert(delayInSamples >= 0 && delayInSamples < size());
        rawData[(leastRecentIndex + 1 + delayInSamples) % size()] = newValue;
    }

    void push(Type valueToAdd) noexcept
    {
        rawData[leastRecentIndex] = valueToAdd;
        leastRecentIndex = leastRecentIndex == 0 ? size() - 1 : leastRecentIndex - 1;
    }

private:
    std::vector<Type> rawData;
    size_t leastRecentIndex = 0;
};

//==============================================================================
class A3AudioProcessor : public juce::AudioProcessor
{
public:
    A3AudioProcessor();
    ~A3AudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void updateEffects();
    void loadImpulseResponse(const juce::String& filename);
    void constructImpulseResponse(float lengthInSeconds);
    
    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // task1
    juce::dsp::Reverb juceReverb;
    juce::dsp::Chorus<float> juceChorus;
    
    // task2
    juce::dsp::Convolution irConvolution;
    
    // task3
    juce::dsp::Convolution constructedConvolution;
    juce::AudioBuffer<float> constructedIR;
    
    // task4
    DelayLine<float> delayLineLeft;
    DelayLine<float> delayLineRight;
    juce::dsp::Oscillator<float> lfoLeft;
    juce::dsp::Oscillator<float> lfoRight;
    
    double sampleRate = 44100.0;
    float previousRate = 0.0f;
    float previousDepth = 0.0f;
    float previousCentreDelay = 0.0f;
    float previousFeedback = 0.0f;
    float previousMix = 0.0f;
    float previousIRLength = -1.0f;
    bool previousStereo = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(A3AudioProcessor)
};
