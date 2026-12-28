cmake_minimum_required(VERSION 3.22)
project(DillaChopper VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# Use local JUCE checkout if available; otherwise fetch JUCE 8.0.4 automatically
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../ferrite76/JUCE/CMakeLists.txt")
    add_subdirectory(../ferrite76/JUCE JUCE)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(DillaChopper
    COMPANY_NAME "Vibe Audio"
    BUNDLE_ID "com.vibeaudio.dillachopper"
    PLUGIN_MANUFACTURER_CODE Vibe
    PLUGIN_CODE Dch1
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Dilla Chopper"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx Modulation
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(DillaChopper)

target_sources(DillaChopper PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(DillaChopper PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DillaChopper
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional UI snapshot utility
option(BUILD_SNAPSHOT_TOOL "Build the UI PNG snapshot helper" OFF)
if(BUILD_SNAPSHOT_TOOL)
    juce_add_console_app(Snapshot PRODUCT_NAME "Snapshot")
    juce_generate_juce_header(Snapshot)
    target_sources(Snapshot PRIVATE Tools/Snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="Dilla Chopper")
    target_link_libraries(Snapshot PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags)
endif()
