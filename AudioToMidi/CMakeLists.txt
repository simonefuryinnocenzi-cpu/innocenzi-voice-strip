cmake_minimum_required(VERSION 3.22)
project(InnocenziAudioToMidi VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(InnocenziAudioToMidi
    COMPANY_NAME "Innocenzi" BUNDLE_ID com.innocenzi.audiotomidi
    PLUGIN_MANUFACTURER_CODE Innc PLUGIN_CODE Iatm
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Innocenzi Audio to MIDI"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT TRUE IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(InnocenziAudioToMidi)
target_sources(InnocenziAudioToMidi PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(InnocenziAudioToMidi PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(InnocenziAudioToMidi PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
