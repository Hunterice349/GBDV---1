cmake_minimum_required(VERSION 3.22)

project(UniversalFXEngine VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Pin JUCE to a known release for reproducible builds.
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(UniversalFXEngine
    COMPANY_NAME "Hunterice Audio"
    BUNDLE_ID "com.hunterice.universalfxengine"
    PLUGIN_MANUFACTURER_CODE Hntr
    PLUGIN_CODE Ufxe
    PRODUCT_NAME "Universal FX Engine"
    DESCRIPTION "Modular multi-effects audio processor"
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(UniversalFXEngine)

target_sources(UniversalFXEngine
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_compile_definitions(UniversalFXEngine
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(UniversalFXEngine
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(UniversalFXEngine PRIVATE /W4 /permissive-)
else()
    target_compile_options(UniversalFXEngine PRIVATE -Wall -Wextra -Wpedantic)
endif()
