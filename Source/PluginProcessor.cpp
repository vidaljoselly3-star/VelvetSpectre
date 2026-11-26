#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    // Curvas de saturación. mode: 0 = Tube, 1 = Tape, 2 = Transistor
    inline float saturate (int mode, float x) noexcept
    {
        switch (mode)
        {
            case 0: // Tube: asimétrica (armónicos pares + impares), el DC se elimina después
            {
                constexpr float bias = 0.22f;
                constexpr float tanhBias = 0.21652f; // tanh (0.22)
                return std::tanh (x + bias) - tanhBias;
            }

            case 1: // Tape: simétrica y suave, compresión redondeada
            {
                const float c = juce::jlimit (-1.0f, 1.0f, x);
                return std::sin (1.5707963f * c);
            }

            default: // Transistor: rodilla más marcada
            {
                const float a = std::abs (x);
                return x / std::cbrt (1.0f + a * a * a);
            }
        }
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout VelvetSpectreAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { VS::ID::xoverLow, 1 }, "Low Crossover",
                    NormalisableRange<float> (60.0f, 800.0f, 1.0f, 0.5f), 200.0f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { VS::ID::xoverHigh, 1 }, "High Crossover",
                    NormalisableRange<float> (1000.0f, 12000.0f, 1.0f, 0.5f), 3500.0f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { VS::ID::driveLow, 1 }, "Low Drive",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 15.0f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { VS::ID::driveMid, 1 }, "Mid Drive",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 10.0f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { VS::ID::driveHigh, 1 }, "High Drive",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { VS::ID::mix, 1 }, "Mix",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { VS::ID::trim, 1 }, "Output Trim",
                    NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { VS::ID::mode, 1 }, "Saturation Mode",
                    StringArray { "Tube", "Tape", "Transistor" }, 1));

    return layout;
}

//==============================================================================
VelvetSpectreAudioProcessor::VelvetSpectreAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VelvetSpectreState", createParameterLayout())
{
    pXLow      = apvts.getRawParameterValue (VS::ID::xoverLow);
    pXHigh     = apvts.getRawParameterValue (VS::ID::xoverHigh);
    pDriveLow  = apvts.getRawParameterValue (VS::ID::driveLow);
    pDriveMid  = apvts.getRawParameterValue (VS::ID::driveMid);
    pDriveHigh = apvts.getRawParameterValue (VS::ID::driveHigh);
    pMix       = apvts.getRawParameterValue (VS::ID::mix);
    pTrim      = apvts.getRawParameterValue (VS::ID::trim);
    pMode      = apvts.getRawParameterValue (VS::ID::mode);

    for (auto& a : bandActivity)
        a.store (0.0f);
}

//==============================================================================
bool VelvetSpectreAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void VelvetSpectreAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlockSize = juce::jmax (1, samplesPerBlock);

    oversampling.initProcessing ((size_t) maxBlockSize);
    oversampling.reset();
    setLatencySamples ((int) std::lround (oversampling.getLatencyInSamples()));

    const double osRate = sampleRate * 2.0;
    juce::dsp::ProcessSpec spec { osRate, (juce::uint32) (maxBlockSize * 2), 2 };

    xover1.prepare (spec);
    xover2.prepare (spec);
    xover2ap.prepare (spec);
    xover1.reset();
    xover2.reset();
    xover2ap.reset();

    xover1.setCutoffFrequency (pXLow->load());
    xover2.setCutoffFrequency (pXHigh->load());
    xover2ap.setCutoffFrequency (pXHigh->load());

    smMix.reset (osRate, 0.03);
    smTrim.reset (osRate, 0.03);
    for (auto& s : smDrive)
        s.reset (osRate, 0.03);

    smMix.setCurrentAndTargetValue (pMix->load() * 0.01f);
    smTrim.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pTrim->load()));
    smDrive[0].setCurrentAndTargetValue (pDriveLow->load() * 0.01f);
    smDrive[1].setCurrentAndTargetValue (pDriveMid->load() * 0.01f);
    smDrive[2].setCurrentAndTargetValue (pDriveHigh->load() * 0.01f);

    // Bloqueador de DC (~15 Hz) para la componente añadida por la saturación
    dcR = 1.0f - (juce::MathConstants<float>::twoPi * 15.0f / (float) osRate);

    for (int b = 0; b < 3; ++b)
        for (int c = 0; c < 2; ++c)
            dcX[b][c] = dcY[b][c] = 0.0f;

    inLevel.store (0.0f);
    outLevel.store (0.0f);
    for (auto& a : bandActivity)
        a.store (0.0f);
}

//==============================================================================
void VelvetSpectreAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();

    if (buffer.getNumChannels() != 2 || numSamples <= 0)
        return;

    const float decay = std::exp (-(float) numSamples / (float) (juce::jmax (1.0, getSampleRate()) * 0.3));

    const float peakIn = juce::jmax (buffer.getMagnitude (0, 0, numSamples),
                                     buffer.getMagnitude (1, 0, numSamples));
    inLevel.store (juce::jmax (peakIn, inLevel.load() * decay));

    // Objetivos de parámetros (con suavizado por muestra)
    smMix.setTargetValue (pMix->load() * 0.01f);
    smTrim.setTargetValue (juce::Decibels::decibelsToGain (pTrim->load()));
    smDrive[0].setTargetValue (pDriveLow->load() * 0.01f);
    smDrive[1].setTargetValue (pDriveMid->load() * 0.01f);
    smDrive[2].setTargetValue (pDriveHigh->load() * 0.01f);

    xover1.setCutoffFrequency (pXLow->load());
    xover2.setCutoffFrequency (pXHigh->load());
    xover2ap.setCutoffFrequency (pXHigh->load());

    const int mode = juce::jlimit (0, 2, juce::roundToInt (pMode->load()));

    for (auto& a : actAccum)
        a = 0.0f;

    juce::dsp::AudioBlock<float> block (buffer);

    for (int start = 0; start < numSamples; start += maxBlockSize)
    {
        const int n = juce::jmin (maxBlockSize, numSamples - start);
        auto sub = block.getSubBlock ((size_t) start, (size_t) n);

        auto osBlock = oversampling.processSamplesUp (sub);
        processOversampled (osBlock, mode);
        oversampling.processSamplesDown (sub);
    }

    const float peakOut = juce::jmax (buffer.getMagnitude (0, 0, numSamples),
                                      buffer.getMagnitude (1, 0, numSamples));
    outLevel.store (juce::jmax (peakOut, outLevel.load() * decay));

    for (int b = 0; b < 3; ++b)
        bandActivity[b].store (juce::jmax (actAccum[b], bandActivity[b].load() * decay));
}

void VelvetSpectreAudioProcessor::processOversampled (juce::dsp::AudioBlock<float> osBlock, int mode)
{
    const int osSamples = (int) osBlock.getNumSamples();
    float* chans[2] = { osBlock.getChannelPointer (0), osBlock.getChannelPointer (1) };

    for (int i = 0; i < osSamples; ++i)
    {
        const float mix  = smMix.getNextValue();
        const float trim = smTrim.getNextValue();

        float drive[3], gain[3], comp[3];

        for (int b = 0; b < 3; ++b)
        {
            drive[b] = smDrive[b].getNextValue();
            gain[b]  = 1.0f + 8.0f * drive[b];
            comp[b]  = 0.15f / saturate (mode, gain[b] * 0.15f); // compensación de nivel
        }

        for (int ch = 0; ch < 2; ++ch)
        {
            const float x = chans[ch][i];

            float low, hi1, mid, high, apLow, apHigh;
            xover1.processSample (ch, x, low, hi1);        // Low | resto
            xover2.processSample (ch, hi1, mid, high);     // Mid | High
            xover2ap.processSample (ch, low, apLow, apHigh); // all-pass para alinear fase de Low

            const float bands[3] = { apLow + apHigh, mid, high };

            float sum = 0.0f;

            for (int b = 0; b < 3; ++b)
            {
                const float dry = bands[b];
                const float wet = saturate (mode, gain[b] * dry) * comp[b];

                // Solo se añade el residuo armónico (wet - dry): mezcla paralela sin peines de fase
                float residual = (wet - dry) * drive[b];
                residual = dcBlock (b, ch, residual);

                actAccum[b] = juce::jmax (actAccum[b], std::abs (residual));
                sum += dry + mix * residual;
            }

            chans[ch][i] = sum * trim;
        }
    }
}

//==============================================================================
juce::AudioProcessorEditor* VelvetSpectreAudioProcessor::createEditor()
{
    return new VelvetSpectreAudioProcessorEditor (*this);
}

void VelvetSpectreAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VelvetSpectreAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VelvetSpectreAudioProcessor();
}
