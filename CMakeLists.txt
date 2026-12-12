cmake_minimum_required(VERSION 3.22)

project(HuntericeRecordsGBDV1 VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)
include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HuntericeRecordsGBDV1
    COMPANY_NAME "Hunterice Audio"
    BUNDLE_ID "com.hunterice.universalfxengine"
    PLUGIN_MANUFACTURER_CODE Hntr
    PLUGIN_CODE Ufxe
    PRODUCT_NAME "Hunterice Records - GBDV-1"
    DESCRIPTION "Hunterice Records - GBDV-1 modular multi-effects audio processor"
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(HuntericeRecordsGBDV1)

# Keep the original 154 artworks in the repository, but embed compact build-only
# derivatives. The catalogue is rewritten with the generated file extensions.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(GBDV_OPTIMIZED_SKIN_DIR "${CMAKE_CURRENT_BINARY_DIR}/gbdv-optimized-skins")
execute_process(
    COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/optimize_skins.py"
            --source "${CMAKE_CURRENT_SOURCE_DIR}/assets/skins"
            --output "${GBDV_OPTIMIZED_SKIN_DIR}"
            --max-image-bytes 3000000
            --pedal-asset "Amp=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/Amp/AMP.png"
            --pedal-asset "Delay=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/Delay/Delay.png"
            --pedal-asset "Drive=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/Drive/Drive.png"
            --pedal-asset "EQ=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/EQ/EQ.png"
            --pedal-asset "Fuzz=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/Fuzz/Fuzz.png"
            --pedal-asset "Modulation=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/Modulation/Chorus Flanger Phaser Tremolo Vibra Phase Liquid Auto Wah Stutt Ring Low Bit.png"
            --pedal-asset "Reverb=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/Reverb/Reverb.png"
            --pedal-asset "RingModulator=${CMAKE_CURRENT_SOURCE_DIR}/Assets/PedalsSkins/RingModulator/Ring Modulator.png"
    RESULT_VARIABLE GBDV_SKIN_OPTIMIZER_RESULT
    OUTPUT_VARIABLE GBDV_SKIN_OPTIMIZER_OUTPUT
    ERROR_VARIABLE GBDV_SKIN_OPTIMIZER_ERROR
)
if(NOT GBDV_SKIN_OPTIMIZER_RESULT EQUAL 0)
    message(FATAL_ERROR
        "GBDV skin optimization failed. Check the asset budget and optimizer output below.\n"
        "${GBDV_SKIN_OPTIMIZER_OUTPUT}\n${GBDV_SKIN_OPTIMIZER_ERROR}")
endif()
message(STATUS "${GBDV_SKIN_OPTIMIZER_OUTPUT}")

file(GLOB_RECURSE GBDV_OPTIMIZED_SKIN_FILES CONFIGURE_DEPENDS
    "${GBDV_OPTIMIZED_SKIN_DIR}/legacy/*.jpg"
    "${GBDV_OPTIMIZED_SKIN_DIR}/inbox/*.jpg"
    "${GBDV_OPTIMIZED_SKIN_DIR}/inbox/*.png"
)
file(GLOB GBDV_OPTIMIZED_PEDAL_FILES CONFIGURE_DEPENDS
    "${GBDV_OPTIMIZED_SKIN_DIR}/pedals/*.jpg"
    "${GBDV_OPTIMIZED_SKIN_DIR}/pedals/*.png"
)
list(SORT GBDV_OPTIMIZED_SKIN_FILES)
list(SORT GBDV_OPTIMIZED_PEDAL_FILES)
list(LENGTH GBDV_OPTIMIZED_SKIN_FILES GBDV_OPTIMIZED_SKIN_COUNT)
list(LENGTH GBDV_OPTIMIZED_PEDAL_FILES GBDV_OPTIMIZED_PEDAL_COUNT)
if(NOT GBDV_OPTIMIZED_SKIN_COUNT EQUAL 154)
    message(FATAL_ERROR
        "Expected exactly 154 optimized embedded skins, found ${GBDV_OPTIMIZED_SKIN_COUNT}.")
endif()
if(NOT GBDV_OPTIMIZED_PEDAL_COUNT EQUAL 8)
    message(FATAL_ERROR
        "Expected exactly 8 optimized embedded pedal artworks, found ${GBDV_OPTIMIZED_PEDAL_COUNT}.")
endif()

juce_add_binary_data(GBDVArtistSkinAssets
    SOURCES
        "${GBDV_OPTIMIZED_SKIN_DIR}/skin-library.json"
        ${GBDV_OPTIMIZED_PEDAL_FILES}
        ${GBDV_OPTIMIZED_SKIN_FILES}
)

target_sources(HuntericeRecordsGBDV1
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SkinGalleryComponent.cpp
        Source/PedalboardComponent.cpp
        Source/FX/EffectRegistry.cpp
        Source/FX/OverdriveDSP.cpp
        Source/FX/FuzzDSP.cpp
        Source/FX/ChorusDSP.cpp
        Source/FX/HardClipDSP.cpp
        Source/FX/PedalModDSP.cpp
        Source/FX/CabinetDSP.cpp
        Source/FX/ParametricEQDSP.cpp
        Source/FX/CompressorDSP.cpp
)

target_compile_definitions(HuntericeRecordsGBDV1
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(HuntericeRecordsGBDV1
    PRIVATE
        GBDVArtistSkinAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(HuntericeRecordsGBDV1 PRIVATE /W4 /permissive-)
else()
    target_compile_options(HuntericeRecordsGBDV1 PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_executable(OverdriveDSPTests tests/OverdriveDSPTests.cpp Source/FX/OverdriveDSP.cpp)
    target_include_directories(OverdriveDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(OverdriveDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(OverdriveDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME OverdriveDSPTests COMMAND OverdriveDSPTests)

    add_executable(FuzzDSPTests tests/FuzzDSPTests.cpp Source/FX/FuzzDSP.cpp)
    target_include_directories(FuzzDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(FuzzDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(FuzzDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME FuzzDSPTests COMMAND FuzzDSPTests)

    add_executable(ChorusDSPTests tests/ChorusDSPTests.cpp Source/FX/ChorusDSP.cpp)
    target_include_directories(ChorusDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(ChorusDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ChorusDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ChorusDSPTests COMMAND ChorusDSPTests)

    add_executable(HardClipDSPTests tests/HardClipDSPTests.cpp Source/FX/HardClipDSP.cpp)
    target_include_directories(HardClipDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(HardClipDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(HardClipDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME HardClipDSPTests COMMAND HardClipDSPTests)

    add_executable(PedalModDSPTests tests/PedalModDSPTests.cpp Source/FX/PedalModDSP.cpp)
    target_include_directories(PedalModDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(PedalModDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(PedalModDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME PedalModDSPTests COMMAND PedalModDSPTests)

    add_executable(CabinetDSPTests tests/CabinetDSPTests.cpp Source/FX/CabinetDSP.cpp)
    target_include_directories(CabinetDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(CabinetDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(CabinetDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME CabinetDSPTests COMMAND CabinetDSPTests)

    add_executable(EffectRegistryTests tests/EffectRegistryTests.cpp Source/FX/EffectRegistry.cpp)
    target_include_directories(EffectRegistryTests PRIVATE Source)
    if(MSVC)
        target_compile_options(EffectRegistryTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(EffectRegistryTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME EffectRegistryTests COMMAND EffectRegistryTests)

    add_executable(ParametricEQDSPTests tests/ParametricEQDSPTests.cpp Source/FX/ParametricEQDSP.cpp)
    target_include_directories(ParametricEQDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(ParametricEQDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ParametricEQDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ParametricEQDSPTests COMMAND ParametricEQDSPTests)

    add_executable(PluginStateSafetyTests tests/PluginStateSafetyTests.cpp)
    target_include_directories(PluginStateSafetyTests PRIVATE Source)
    if(MSVC)
        target_compile_options(PluginStateSafetyTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(PluginStateSafetyTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME PluginStateSafetyTests COMMAND PluginStateSafetyTests)

    add_executable(CompressorDSPTests tests/CompressorDSPTests.cpp Source/FX/CompressorDSP.cpp)
    target_include_directories(CompressorDSPTests PRIVATE Source)
    if(MSVC)
        target_compile_options(CompressorDSPTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(CompressorDSPTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME CompressorDSPTests COMMAND CompressorDSPTests)

    add_executable(EffectDSPStressTests
        tests/EffectDSPStressTests.cpp
        Source/FX/OverdriveDSP.cpp
        Source/FX/FuzzDSP.cpp
        Source/FX/HardClipDSP.cpp
        Source/FX/ChorusDSP.cpp
        Source/FX/PedalModDSP.cpp
        Source/FX/CabinetDSP.cpp
        Source/FX/ParametricEQDSP.cpp
    )
    target_include_directories(EffectDSPStressTests PRIVATE Source)
    if(MSVC)
        target_compile_options(EffectDSPStressTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(EffectDSPStressTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME EffectDSPStressTests COMMAND EffectDSPStressTests)
    add_executable(PedalInstanceChainTests tests/PedalInstanceChainTests.cpp)
    target_include_directories(PedalInstanceChainTests PRIVATE Source)
    if(MSVC)
        target_compile_options(PedalInstanceChainTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(PedalInstanceChainTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME PedalInstanceChainTests COMMAND PedalInstanceChainTests)

    add_executable(PedalInstanceChainStateTests tests/PedalInstanceChainStateTests.cpp)
    target_include_directories(PedalInstanceChainStateTests PRIVATE Source)
    if(MSVC)
        target_compile_options(PedalInstanceChainStateTests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(PedalInstanceChainStateTests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME PedalInstanceChainStateTests COMMAND PedalInstanceChainStateTests)

endif()
