cmake_minimum_required(VERSION 3.22)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS High Sierra and later")
endif()
project(InnocenziNeuralConsole VERSION 1.0.0)

# NAM Core requires C++20 (the rest of the suite is C++17; this plugin is
# built in its own CMake project like the other five, so only this target
# moves to C++20). No std::filesystem is used anywhere: see
# patch_nam_core.cmake, which rewrites NAM Core's path parameters to
# std::string so the 10.13 deployment target holds.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# NeuralAmpModelerCore (MIT) v0.6.2: WaveNet (A1 + A2 fast path), LSTM,
# ConvNet, Linear, slimmable/container models. Eigen comes from NAM Core's
# own submodule; nlohmann/json is vendored in the NAM Core repo. Nothing is
# vendored into this repo.
FetchContent_Declare(NAMCore
    GIT_REPOSITORY https://github.com/sdatkinson/NeuralAmpModelerCore.git
    GIT_TAG v0.6.2
    GIT_SHALLOW TRUE
    GIT_SUBMODULES Dependencies/eigen
    PATCH_COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/patch_nam_core.cmake)
FetchContent_GetProperties(NAMCore)
if(NOT namcore_POPULATED)
    FetchContent_Populate(NAMCore)
endif()

file(GLOB NAM_SOURCES
    ${namcore_SOURCE_DIR}/NAM/*.cpp
    ${namcore_SOURCE_DIR}/NAM/wavenet/*.cpp)

juce_add_plugin(InnocenziNeuralConsole
    COMPANY_NAME "Innocenzi"
    PLUGIN_MANUFACTURER_CODE Innc
    PLUGIN_CODE Inco
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Innocenzi Neural Console"
    BUNDLE_ID com.innocenzi.neuralconsole
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(InnocenziNeuralConsole)

target_sources(InnocenziNeuralConsole PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    ${NAM_SOURCES})

target_include_directories(InnocenziNeuralConsole PRIVATE
    ${namcore_SOURCE_DIR}
    ${namcore_SOURCE_DIR}/Dependencies/eigen
    ${namcore_SOURCE_DIR}/Dependencies/nlohmann)

target_compile_definitions(InnocenziNeuralConsole PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    NAM_ENABLE_A2_FAST=1
    NAM_SAMPLE_FLOAT=1)

if(APPLE)
    target_compile_options(InnocenziNeuralConsole PRIVATE -O3 -ffast-math)
endif()

# No LTO here: NAM Core is heavy template code and LTO would blow up the
# free Codemagic build time; -O3 is enough.
target_link_libraries(InnocenziNeuralConsole PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)
