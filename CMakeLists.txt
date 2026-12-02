cmake_minimum_required(VERSION 3.22)

# Werkt op macOS 11 (Big Sur) en nieuwer, Intel en Apple Silicon
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimale macOS-versie")

project(VocalRack VERSION 0.1.4 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# JUCE zoeken: standaard je eigen map ~/JUCE.
# Andere plek? Bouw dan met: ./build.sh /pad/naar/JUCE
# Niet gevonden? Dan wordt JUCE 8 automatisch van GitHub gehaald.
# ---------------------------------------------------------------------------
set(JUCE_DIR "$ENV{HOME}/JUCE" CACHE PATH "Pad naar je JUCE-map")

if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "JUCE gevonden in ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    message(STATUS "Geen JUCE in ${JUCE_DIR} - JUCE 8 wordt gedownload")
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

# ---------------------------------------------------------------------------
# De plugin zelf
# ---------------------------------------------------------------------------
juce_add_plugin(VocalRack
    COMPANY_NAME "VocalRack Audio"          # pas aan naar je eigen naam/merk
    BUNDLE_ID "com.vocalrack.vocalrack"
    PLUGIN_MANUFACTURER_CODE Vrka           # 4 tekens, minstens 1 hoofdletter
    PLUGIN_CODE Vrk1                        # 4 tekens, uniek per plugin
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Vocal Rack"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE      # nodig voor de Standalone-app (microfoon)
    MICROPHONE_PERMISSION_TEXT "Vocal Rack gebruikt je microfoon om je stem te bewerken."
    VST3_CATEGORIES Fx Dynamics EQ Reverb Delay
    COPY_PLUGIN_AFTER_BUILD TRUE)           # zet hem na het bouwen meteen in je Plug-Ins map

# Eigen artwork (ox.svg, dragon.svg) als binary data, zodat de plugin het
# zonder losse bestanden kan tekenen. De header heet BinaryData.h.
juce_add_binary_data(VocalRackArt
    SOURCES
        art/ox.svg
        art/dragon.svg)

target_sources(VocalRack
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/EQGraph.cpp
        Source/EQStrip.cpp
        Source/EQFaders.cpp
        Source/MultibandPanel.cpp)

target_include_directories(VocalRack PRIVATE Source)

target_compile_definitions(VocalRack
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(VocalRack
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        VocalRackArt
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# LTO maakt de plugin een klein beetje sneller, maar het linken duurt dan veel langer.
# Standaard uit; de installer zet hem aan (./build.sh --release).
option(VOCALRACK_LTO "Link Time Optimization (trager bouwen)" OFF)
if(VOCALRACK_LTO)
    target_link_libraries(VocalRack PUBLIC juce::juce_recommended_lto_flags)
endif()
