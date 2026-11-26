#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include "VelvetSpectrePresets.h"

class VelvetSpectreAudioProcessor : public juce::AudioProcessor
{
public:
    VelvetSpectreAudioProcessor();
    ~VelvetSpectreAudioProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==========================================================================
    const juce::String getName() const override { return "VelvetSpectre by Vidal"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==========================================================================
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==========================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Medidores (lectura desde el hilo de la interfaz)
    float getInputLevel() const noexcept  { return inLevel.load(); }
    float getOutputLevel() const noexcept { return outLevel.load(); }
    float getBandActivity (int band) const noexcept
    {
        return bandActivity[juce::jlimit (0, 2, band)].load();
    }

private:
    void processOversampled (juce::dsp::AudioBlock<float> osBlock, int mode);

    inline float dcBlock (int band, int ch, float in) noexcept
    {
        float& x1 = dcX[band][ch];
        float& y1 = dcY[band][ch];
        const float out = in - x1 + dcR * y1;
        x1 = in;
        y1 = out;
        return out;
    }

    // Sobremuestreo x2 (el procesado completo, incluida la mezcla, ocurre dentro)
    juce::dsp::Oversampling<float> oversampling { 2, 1,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };

    // Crossovers Linkwitz-Riley de 4º orden (3 bandas, suma plana)
    juce::dsp::LinkwitzRileyFilter<float> xover1, xover2, xover2ap;

    juce::SmoothedValue<float> smMix, smTrim;
    juce::SmoothedValue<float> smDrive[3];

    float dcX[3][2] {};
    float dcY[3][2] {};
    float dcR = 0.999f;
    float actAccum[3] { 0.0f, 0.0f, 0.0f };
    int   maxBlockSize = 512;

    std::atomic<float>* pXLow = nullptr;
    std::atomic<float>* pXHigh = nullptr;
    std::atomic<float>* pDriveLow = nullptr;
    std::atomic<float>* pDriveMid = nullptr;
    std::atomic<float>* pDriveHigh = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pTrim = nullptr;
    std::atomic<float>* pMode = nullptr;

    std::atomic<float> inLevel { 0.0f };
    std::atomic<float> outLevel { 0.0f };
    std::atomic<float> bandActivity[3];

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetSpectreAudioProcessor)
};
