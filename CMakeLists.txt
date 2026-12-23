cmake_minimum_required(VERSION 3.22)
project(AMTunerV3Pro VERSION 3.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "Path to JUCE")
add_subdirectory("${JUCE_DIR}" JUCE)

juce_add_plugin(AMTunerV3Pro
    COMPANY_NAME "Ashraf M Prd"
    PLUGIN_MANUFACTURER_CODE AshM
    PLUGIN_CODE AmT3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_ARA_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS Standalone VST3
    PRODUCT_NAME "AM Tuner V3"
    VST3_CATEGORIES Fx "Pitch Shift"
)

target_sources(AMTunerV3Pro PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(AMTunerV3Pro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(AMTunerV3Pro PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
