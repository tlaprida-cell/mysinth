cmake_minimum_required(VERSION 3.22)
project(MiSynth VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(MiSynth
    PRODUCT_NAME "MiSynth" COMPANY_NAME "MiEstudio"
    PLUGIN_MANUFACTURER_CODE Mies PLUGIN_CODE Msy1
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE FORMATS VST3)
target_sources(MiSynth PRIVATE src/Plugin.cpp)
target_compile_definitions(MiSynth PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(MiSynth PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
