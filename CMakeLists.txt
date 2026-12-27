cmake_minimum_required(VERSION 3.22)
project(GBS_MarkIII VERSION 1.4.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
add_subdirectory(JUCE)
juce_add_plugin(GBS_MarkIII
    COMPANY_NAME "BandiveEmulation"
    BUNDLE_ID "com.bandiveemulation.gbsmarkiii"
    VERSION "1.4.0"
    IS_SYNTH FALSE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "GBS Mark III a besoin d'accéder à votre interface audio pour traiter le son."
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Bndv PLUGIN_CODE Gbs3
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "GBS Mark III"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
target_sources(GBS_MarkIII PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)
target_compile_definitions(GBS_MarkIII PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(GBS_MarkIII PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
