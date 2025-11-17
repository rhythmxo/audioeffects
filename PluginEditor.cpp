#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
A3AudioProcessorEditor::A3AudioProcessorEditor(A3AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(750, 550);
    
   
    getLookAndFeel().setColour(juce::Slider::thumbColourId, juce::Colour(0xff9b59b6));
    getLookAndFeel().setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff6b2d8f));
    getLookAndFeel().setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3a3a3a));
    getLookAndFeel().setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    getLookAndFeel().setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff6b2d8f));
    getLookAndFeel().setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a2a2a));
    getLookAndFeel().setColour(juce::ComboBox::textColourId, juce::Colours::white);
    getLookAndFeel().setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff6b2d8f));
    getLookAndFeel().setColour(juce::ComboBox::arrowColourId, juce::Colour(0xff9b59b6));
    getLookAndFeel().setColour(juce::TextButton::buttonColourId, juce::Colour(0xff6b2d8f));
    getLookAndFeel().setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    getLookAndFeel().setColour(juce::ToggleButton::textColourId, juce::Colours::white);
    getLookAndFeel().setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff9b59b6));

    
    effectTypeMenu.addItem("JUCE Reverb", 1);
    effectTypeMenu.addItem("JUCE Chorus", 2);
    effectTypeMenu.addItem("IR Reverb", 3);
    effectTypeMenu.addItem("Constructed IR", 4);
    effectTypeMenu.addItem("Custom Chorus", 5);
    effectTypeMenu.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(effectTypeMenu);

    // reverb sliders
    auto setupSlider = [this](juce::Slider& slider, const juce::String& suffix = "") {
        slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
        slider.setTextValueSuffix(suffix);
        addAndMakeVisible(slider);
        slider.setVisible(false);
    };

    setupSlider(roomSizeSlider);
    setupSlider(dampingSlider);
    setupSlider(wetLevelSlider);
    setupSlider(dryLevelSlider);
    setupSlider(widthSlider);

    // chorus sliders (
    setupSlider(chorusRateSlider, " Hz");
    setupSlider(chorusDepthSlider);
    setupSlider(chorusDelaySlider, " ms");
    setupSlider(chorusFeedbackSlider);
    setupSlider(chorusMixSlider);
    
    chorusStereoButton.setButtonText("Stereo");
    addAndMakeVisible(chorusStereoButton);
    chorusStereoButton.setVisible(false);

    // IR type
    irTypeMenu.addItem("Deep Space", 1);
    irTypeMenu.addItem("Masonic Lodge", 2);
    irTypeMenu.addItem("Parking Garage", 3);
    irTypeMenu.addItem("Ruby Room", 4);
    irTypeMenu.addItem("Small Prehistoric Cave", 5);
    irTypeMenu.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(irTypeMenu);
    irTypeMenu.setVisible(false);

    loadIRButton.setButtonText("Load Custom IR...");
    addAndMakeVisible(loadIRButton);
    loadIRButton.setVisible(false);
    loadIRButton.onClick = [this] {
        auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        auto* chooser = new juce::FileChooser("Select an impulse response file", juce::File(), "*.wav");
        
        chooser->launchAsync(chooserFlags, [this, chooser](const juce::FileChooser& fc) {
            auto file = fc.getResult();
            if (file.existsAsFile())
            {
                // Pass the full path for custom IRs
                audioProcessor.loadImpulseResponse(file.getFullPathName());
            }
            delete chooser;
        });
    };

    // IR slider
    setupSlider(irLengthSlider, " sec");
    irLengthSlider.setVisible(false);

    
    effectTypeValue = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "EFFECTTYPE", effectTypeMenu);

    roomSizeValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "ROOMSIZE", roomSizeSlider);
    dampingValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "DAMPING", dampingSlider);
    wetLevelValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "WETLEVEL", wetLevelSlider);
    dryLevelValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "DRYLEVEL", dryLevelSlider);
    widthValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "WIDTH", widthSlider);

    chorusRateValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "CHORUSRATE", chorusRateSlider);
    chorusDepthValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "CHORUSDEPTH", chorusDepthSlider);
    chorusDelayValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "CHORUSDELAY", chorusDelaySlider);
    chorusFeedbackValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "CHORUSFEEDBACK", chorusFeedbackSlider);
    chorusMixValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "CHORUSMIX", chorusMixSlider);
    chorusStereoValue = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "CHORUSSTEREO", chorusStereoButton);

    irTypeValue = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "IRTYPE", irTypeMenu);
    irTypeMenu.onChange = [this] {
        const juce::StringArray irFiles = {
            "Deep Space.wav",
            "Masonic Lodge.wav",
            "Parking Garage.wav",
            "Ruby Room.wav",
            "Small Prehistoric Cave.wav"
        };
        int index = irTypeMenu.getSelectedId() - 1;
        if (index >= 0 && index < irFiles.size())
        {
            audioProcessor.loadImpulseResponse(irFiles[index]);
        }
    };

    irLengthValue = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "IRLENGTH", irLengthSlider);
  
    irLengthSlider.onDragEnd = [this] {
        audioProcessor.constructImpulseResponse(irLengthSlider.getValue());
    };
    
  
    audioProcessor.constructImpulseResponse(irLengthSlider.getValue());

    startTimerHz(30);
}

A3AudioProcessorEditor::~A3AudioProcessorEditor()
{
}

//==============================================================================
void A3AudioProcessorEditor::paint(juce::Graphics& g)
{
   
    g.fillAll(juce::Colour(0xff0a0a0a));
    
    auto bounds = getLocalBounds();


    juce::Rectangle<int> titleArea = bounds.removeFromTop(70);
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xff6b2d8f), 0, 0,
        juce::Colour(0xff4a1d6b), 0, 70.0f, false));
    g.fillRect(titleArea);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(32.0f, juce::Font::bold));
    g.drawText("Audio Effects", titleArea.reduced(0, 10), juce::Justification::centred);

   

  
    juce::Rectangle<int> contentArea = bounds.reduced(35);

   
    g.setColour(juce::Colour(0xff6b2d8f).withAlpha(0.3f));
    g.fillRoundedRectangle(contentArea.toFloat().expanded(2), 12.0f);
    
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRoundedRectangle(contentArea.toFloat(), 10.0f);

    g.setColour(juce::Colour(0xff6b2d8f));
    g.drawRoundedRectangle(contentArea.toFloat(), 10.0f, 2.0f);

    
    g.setColour(juce::Colour(0xffdddddd));
    g.setFont(juce::Font(14.0f, juce::Font::bold));

    int contentX = contentArea.getX();
    int contentWidth = contentArea.getWidth();


    int labelY = contentArea.getY() + 85;

    if (currentEffectType == 1) // JUCE reverb
    {
        int sliderSpacing = contentWidth / 5;
        for (int i = 0; i < 5; ++i)
        {
            int centreX = contentX + (i * sliderSpacing) + (sliderSpacing / 2);
            juce::String label;
            switch (i)
            {
                case 0: label = "ROOM SIZE"; break;
                case 1: label = "DAMPING"; break;
                case 2: label = "WET LEVEL"; break;
                case 3: label = "DRY LEVEL"; break;
                case 4: label = "WIDTH"; break;
            }
            g.drawText(label, centreX - 60, labelY, 120, 20, juce::Justification::centred);
        }
    }
    else if (currentEffectType == 2 || currentEffectType == 5) // chorus
    {
        int sliderSpacing = contentWidth / 5;
        for (int i = 0; i < 5; ++i)
        {
            int centreX = contentX + (i * sliderSpacing) + (sliderSpacing / 2);
            juce::String label;
            switch (i)
            {
                case 0: label = "RATE"; break;
                case 1: label = "DEPTH"; break;
                case 2: label = "DELAY"; break;
                case 3: label = "FEEDBACK"; break;
                case 4: label = "MIX"; break;
            }
            g.drawText(label, centreX - 60, labelY, 120, 20, juce::Justification::centred);
        }
    }
    else if (currentEffectType == 3) // IR Reverb
    {
        g.setFont(juce::Font(16.0f, juce::Font::bold));
       
        g.drawText("IMPULSE RESPONSE SELECTION",
                   contentArea.removeFromTop(40),
                   juce::Justification::centred);
    }
    else if (currentEffectType == 4) // cnstructed IR
    {
        g.setFont(juce::Font(16.0f, juce::Font::bold));
        g.drawText("REVERB LENGTH",
                   contentArea.getX(), labelY,
                   contentWidth, 20,
                   juce::Justification::centred);
    }
}

void A3AudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    
    area.removeFromTop(70);

  
    juce::Rectangle<int> content = area.reduced(35);


    auto menuArea = content.removeFromTop(45);
    effectTypeMenu.setBounds(menuArea.reduced(120, 5));

   
    content.removeFromTop(30);

   
    const int contentX      = content.getX();
    const int contentY      = content.getY();
    const int contentWidth  = content.getWidth();
    const int contentHeight = content.getHeight();
    juce::ignoreUnused(contentHeight);

  
    const int numSliders        = 5;
    const int sliderSpacing     = contentWidth / numSliders;
    const int sliderWidth       = sliderSpacing - 20;
    const int sliderHeight      = 140;
    const int slidersTopY       = contentY + 70;  // under labels

    if (currentEffectType == 1) // JUCE reverb
    {
        juce::Slider* sliders[numSliders] = {
            &roomSizeSlider, &dampingSlider, &wetLevelSlider, &dryLevelSlider, &widthSlider
        };

        for (int i = 0; i < numSliders; ++i)
        {
            int centreX = contentX + (i * sliderSpacing) + (sliderSpacing / 2);
            sliders[i]->setBounds(centreX - sliderWidth / 2,
                                  slidersTopY,
                                  sliderWidth,
                                  sliderHeight);
        }
    }
    else if (currentEffectType == 2 || currentEffectType == 5) // chorus
    {
        juce::Slider* sliders[numSliders] = {
            &chorusRateSlider, &chorusDepthSlider, &chorusDelaySlider,
            &chorusFeedbackSlider, &chorusMixSlider
        };

        for (int i = 0; i < numSliders; ++i)
        {
            int centreX = contentX + (i * sliderSpacing) + (sliderSpacing / 2);
            sliders[i]->setBounds(centreX - sliderWidth / 2,
                                  slidersTopY,
                                  sliderWidth,
                                  sliderHeight);
        }

        if (currentEffectType == 5)
        {
            
            const int buttonWidth  = 120;
            const int buttonHeight = 35;
            const int buttonX      = content.getCentreX() - buttonWidth / 2;
            const int buttonY      = slidersTopY + sliderHeight + 30;

            chorusStereoButton.setBounds(buttonX, buttonY, buttonWidth, buttonHeight);
        }
    }
    else if (currentEffectType == 3) // IR Reverb
    {
        
        const int menuWidth  = juce::jmin(420, contentWidth - 40);
        const int menuHeight = 35;
        const int menuX      = content.getCentreX() - menuWidth / 2;
        const int menuY      = contentY + 80;

        irTypeMenu.setBounds(menuX, menuY, menuWidth, menuHeight);

     
        const int buttonWidth  = 240;
        const int buttonHeight = 45;
        const int buttonX      = content.getCentreX() - buttonWidth / 2;
        const int buttonY      = menuY + menuHeight + 40;

        loadIRButton.setBounds(buttonX, buttonY, buttonWidth, buttonHeight);
    }
    else if (currentEffectType == 4) // constructed IR
    {
        const int sliderW = 170;
        const int sliderH = 140;
        const int sliderX = content.getCentreX() - sliderW / 2;
        const int sliderY = contentY + 90;

        irLengthSlider.setBounds(sliderX, sliderY, sliderW, sliderH);
    }
}

void A3AudioProcessorEditor::timerCallback()
{
    int effectType = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("EFFECTTYPE"));

    if (effectType != currentEffectType)
    {
        currentEffectType = effectType;

       
        roomSizeSlider.setVisible(false);
        dampingSlider.setVisible(false);
        wetLevelSlider.setVisible(false);
        dryLevelSlider.setVisible(false);
        widthSlider.setVisible(false);
        chorusRateSlider.setVisible(false);
        chorusDepthSlider.setVisible(false);
        chorusDelaySlider.setVisible(false);
        chorusFeedbackSlider.setVisible(false);
        chorusMixSlider.setVisible(false);
        chorusStereoButton.setVisible(false);
        irTypeMenu.setVisible(false);
        loadIRButton.setVisible(false);
        irLengthSlider.setVisible(false);

        // show relevant controls
        if (effectType == 1) // JUCE Reverb
        {
            roomSizeSlider.setVisible(true);
            dampingSlider.setVisible(true);
            wetLevelSlider.setVisible(true);
            dryLevelSlider.setVisible(true);
            widthSlider.setVisible(true);
        }
        else if (effectType == 2) // JUCE chorus
        {
            chorusRateSlider.setVisible(true);
            chorusDepthSlider.setVisible(true);
            chorusDelaySlider.setVisible(true);
            chorusFeedbackSlider.setVisible(true);
            chorusMixSlider.setVisible(true);
        }
        else if (effectType == 3) // IR Reverb
        {
            irTypeMenu.setVisible(true);
            loadIRButton.setVisible(true);
        }
        else if (effectType == 4)// constructed IR
        {
            irLengthSlider.setVisible(true);
        }
        else if (effectType == 5) // custom chorus
        {
            chorusRateSlider.setVisible(true);
            chorusDepthSlider.setVisible(true);
            chorusDelaySlider.setVisible(true);
            chorusFeedbackSlider.setVisible(true);
            chorusMixSlider.setVisible(true);
            chorusStereoButton.setVisible(true);
        }

        resized();
        repaint();
    }
}
