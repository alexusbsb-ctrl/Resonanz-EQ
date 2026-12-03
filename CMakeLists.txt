cmake_minimum_required(VERSION 3.22)
project(ResonanzEQ VERSION 1.0.1 LANGUAGES CXX)
if(NOT WIN32)
    message(FATAL_ERROR "Resonanz EQ is Windows-only.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.10
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ResonanzEQ
    COMPANY_NAME "Resonanz Audio"
    BUNDLE_ID "com.resonanzaudio.resonanzeq"
    PLUGIN_MANUFACTURER_CODE Rnza
    PLUGIN_CODE RnEQ
    FORMATS VST3
    PRODUCT_NAME "Resonanz EQ"
    DESCRIPTION "Physically-inspired resonant equalizer"
    IS_SYNTH FALSE IS_MIDI_EFFECT FALSE
    NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

# Generate JuceHeader.h and attach its generated include directory to this target.
juce_generate_juce_header(ResonanzEQ)

target_sources(ResonanzEQ PRIVATE
    Source/PluginProcessor.cpp Source/PluginProcessor.h
    Source/PluginEditor.cpp Source/PluginEditor.h)
target_compile_definitions(ResonanzEQ PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ResonanzEQ PRIVATE
    juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
if(MSVC)
    target_compile_options(ResonanzEQ PRIVATE /W4 /permissive-)
endif()
