#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace VS
{
    //==========================================================================
    // IDs de parámetros (compartidos por procesador, editor y presets)
    namespace ID
    {
        inline constexpr const char* xoverLow  = "xoverLow";
        inline constexpr const char* xoverHigh = "xoverHigh";
        inline constexpr const char* driveLow  = "driveLow";
        inline constexpr const char* driveMid  = "driveMid";
        inline constexpr const char* driveHigh = "driveHigh";
        inline constexpr const char* mix       = "mix";
        inline constexpr const char* trim      = "trim";
        inline constexpr const char* mode      = "mode";
    }

    //==========================================================================
    // Modo de saturación: 0 = Tube, 1 = Tape, 2 = Transistor
    struct Preset
    {
        const char* name;
        float xLow;    // Hz
        float xHigh;   // Hz
        float dLow;    // %
        float dMid;    // %
        float dHigh;   // %
        float mix;     // %
        float trim;    // dB
        int   mode;
    };

    inline const std::array<Preset, 5>& getPresets()
    {
        static const std::array<Preset, 5> presets { {
            { "Default (Clean)",              200.0f, 3500.0f, 15.0f, 10.0f, 20.0f, 50.0f,  0.0f, 1 },
            { "Vocal Air & Silk",             150.0f, 4500.0f,  5.0f, 20.0f, 55.0f, 40.0f, -1.0f, 0 },
            { "Warm Bass Weight",             120.0f, 2500.0f, 60.0f, 20.0f,  5.0f, 55.0f, -1.5f, 1 },
            { "Brass & Percussion Shine",     250.0f, 3000.0f, 10.0f, 40.0f, 50.0f, 60.0f, -2.0f, 2 },
            { "Master Velvet Polish",         180.0f, 5000.0f, 20.0f, 15.0f, 30.0f, 30.0f, -0.5f, 0 }
        } };
        return presets;
    }

    //==========================================================================
    // ComboBox de presets (esquina superior derecha del editor)
    class PresetSelector : public juce::Component
    {
    public:
        explicit PresetSelector (juce::AudioProcessorValueTreeState& state)
            : apvts (state)
        {
            const auto& presets = getPresets();

            for (size_t i = 0; i < presets.size(); ++i)
                box.addItem (presets[i].name, (int) i + 1);

            const int saved = juce::jlimit (0, (int) presets.size() - 1,
                                            (int) apvts.state.getProperty ("presetIndex", 0));
            box.setSelectedId (saved + 1, juce::dontSendNotification);
            box.setJustificationType (juce::Justification::centredLeft);
            box.onChange = [this] { applyPreset (box.getSelectedId() - 1); };

            addAndMakeVisible (box);
        }

        void resized() override { box.setBounds (getLocalBounds()); }

        juce::ComboBox& getComboBox() noexcept { return box; }

        void applyPreset (int index)
        {
            const auto& presets = getPresets();

            if (index < 0 || index >= (int) presets.size())
                return;

            const auto& p = presets[(size_t) index];

            apvts.state.setProperty ("presetIndex", index, nullptr);

            setParam (ID::xoverLow,  p.xLow);
            setParam (ID::xoverHigh, p.xHigh);
            setParam (ID::driveLow,  p.dLow);
            setParam (ID::driveMid,  p.dMid);
            setParam (ID::driveHigh, p.dHigh);
            setParam (ID::mix,       p.mix);
            setParam (ID::trim,      p.trim);
            setParam (ID::mode,      (float) p.mode);
        }

    private:
        void setParam (const char* id, float value)
        {
            if (auto* param = apvts.getParameter (id))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 (value));
                param->endChangeGesture();
            }
        }

        juce::AudioProcessorValueTreeState& apvts;
        juce::ComboBox box;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetSelector)
    };
}
