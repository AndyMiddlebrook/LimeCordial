cmake_minimum_required(VERSION 3.15)
project(LimeCordial VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")

# macOS: suppress Xcode 15 deprecation warnings (same fix used in DS1-Distortion)
if(APPLE)
    add_compile_options(
        -Wno-deprecated-declarations
        -Wno-unguarded-availability-new
        -Wno-error=unguarded-availability-new
    )
    add_compile_definitions(JUCE_SILENCE_XCODE_15_WARNING=1)
    set(PLUGIN_FORMATS VST3 AU)
else()
    set(PLUGIN_FORMATS VST3)
endif()

if(DEFINED ENV{JUCE_DIR})
    set(JUCE_PATH $ENV{JUCE_DIR})
elseif(WIN32)
    set(JUCE_PATH "C:/Users/aphmi/Documents/JUCE")
else()
    set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../../JUCE")
endif()
add_subdirectory(${JUCE_PATH} ${CMAKE_CURRENT_BINARY_DIR}/JUCE)
juce_add_plugin(LimeCordial
    COMPANY_NAME "The Physics of Sound"
    BUNDLE_ID "com.thephysicsofsound.limecordial"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Plst
    PLUGIN_CODE LmCd
    FORMATS ${PLUGIN_FORMATS}
    PRODUCT_NAME "Lime Cordial")
target_sources(LimeCordial PRIVATE PluginEditor.cpp PluginProcessor.cpp)
target_compile_definitions(LimeCordial PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(LimeCordial
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
