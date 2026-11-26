#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "VelvetSpectrePresets.h"

//==============================================================================
// Paleta crema / gris (misma línea que VelvetComp)
namespace VSColour
{
    inline const juce::Colour ink      { 0xff3a3833 };
    inline const juce::Colour inkSoft  { 0xff6f6a5f };
    inline const juce::Colour orange   { 0xffe8772e };
    inline const juce::Colour orangeHi { 0xffff9a4d };
    inline const juce::Colour orangeLo { 0xffd9651c };
    inline const juce::Colour cream    { 0xfff4efe3 };
    inline const juce::Colour creamHi  { 0xfffaf7ef };
    inline const juce::Colour creamLo  { 0xffd3cdbf };
    inline const juce::Colour edge     { 0xff8f8a7e };
    inline const juce::Colour display  { 0xff2a2926 };
}

//==============================================================================
class VelvetLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VelvetLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    int getSliderThumbRadius (juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

//==============================================================================
class VelvetSpectreAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit VelvetSpectreAudioProcessorEditor (VelvetSpectreAudioProcessor&);
    ~VelvetSpectreAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setModeParam (int modeIndex);
    void syncModeButtons();
    void configureKnob (juce::Slider&);
    void configureFader (juce::Slider&);
    void drawDisplay (juce::Graphics&, juce::Rectangle<float> area);
    void drawMeter (juce::Graphics&, juce::Rectangle<int> area, float level01);

    VelvetSpectreAudioProcessor& proc;
    VelvetLookAndFeel lnf;   // debe vivir más que los componentes

    juce::Slider xLowKnob, xHighKnob, dLowKnob, dMidKnob, dHighKnob;
    juce::Slider mixFader, trimFader;
    juce::TextButton modeButtons[3];

    VS::PresetSelector presetSelector;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> xLowAtt, xHighAtt, dLowAtt, dMidAtt, dHighAtt, mixAtt, trimAtt;

    juce::Rectangle<int> cardBounds, displayBounds, meterInBounds, meterOutBounds;
    float meterIn = 0.0f, meterOut = 0.0f;
    float bandDisp[3] { 0.0f, 0.0f, 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetSpectreAudioProcessorEditor)
};
