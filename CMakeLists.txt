cmake_minimum_required(VERSION 3.22)

project(VelvetSpectre VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Runtime de MSVC enlazado estáticamente: el plugin no necesita instalar
# el Visual C++ Redistributable en el PC donde se use (REAPER, etc.).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VelvetSpectre
    COMPANY_NAME                 "Vidal"
    PLUGIN_MANUFACTURER_CODE     Vdal
    PLUGIN_CODE                  VlSp
    BUNDLE_ID                    com.vidal.velvetspectre
    FORMATS                      VST3
    PRODUCT_NAME                 "VelvetSpectre by Vidal"
    VST3_CATEGORIES              Fx Distortion
    IS_SYNTH                     FALSE
    NEEDS_MIDI_INPUT             FALSE
    NEEDS_MIDI_OUTPUT            FALSE
    IS_MIDI_EFFECT               FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS  FALSE
    COPY_PLUGIN_AFTER_BUILD      FALSE)

target_sources(VelvetSpectre
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/VelvetSpectrePresets.h)

target_compile_definitions(VelvetSpectre
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VelvetSpectre
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_options(VelvetSpectre PRIVATE /utf-8 /MP)
endif()
