#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class A3AudioProcessorEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    A3AudioProcessorEditor(A3AudioProcessor&);
    ~A3AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    A3AudioProcessor& audioProcessor;

   
    juce::ComboBox effectTypeMenu;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> effectTypeValue;

   
    juce::Slider roomSizeSlider;
    juce::Slider dampingSlider;
    juce::Slider wetLevelSlider;
    juce::Slider dryLevelSlider;
    juce::Slider widthSlider;
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> roomSizeValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dampingValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> wetLevelValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dryLevelValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthValue;

   
    juce::Slider chorusRateSlider;
    juce::Slider chorusDepthSlider;
    juce::Slider chorusDelaySlider;
    juce::Slider chorusFeedbackSlider;
    juce::Slider chorusMixSlider;
    juce::ToggleButton chorusStereoButton;
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusRateValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusDepthValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusDelayValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusFeedbackValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusMixValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chorusStereoValue;

   
    juce::ComboBox irTypeMenu;
    juce::TextButton loadIRButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> irTypeValue;

    
    juce::Slider irLengthSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> irLengthValue;

    int currentEffectType = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(A3AudioProcessorEditor)
};
