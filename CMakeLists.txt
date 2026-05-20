cmake_minimum_required(VERSION 3.15)

project(SimpleSynth VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(JUCE)

juce_add_plugin(SimpleSynth
    COMPANY_NAME "MyCompany"
    PLUGIN_MANUFACTURER_CODE Juce
    PLUGIN_CODE SimS
    FORMATS VST3 Standalone
    PRODUCT_NAME "SimpleSynth")

target_sources(SimpleSynth
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SynthVoice.cpp
        Source/SynthSound.cpp
        Source/WaveformDisplay.cpp)

target_include_directories(SimpleSynth
    PRIVATE
        Source)

target_compile_definitions(SimpleSynth
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SimpleSynth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
