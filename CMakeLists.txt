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
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(HuntericeRecordsGBDV1
        PRIVATE
            /W4
            /permissive-
            # Enable function/data COMDAT sections so the linker can discard
            # unreachable code and constants in the final Release VST3.
            $<$<CONFIG:Release>:/Gy>
            $<$<CONFIG:Release>:/Gw>
    )
    target_link_options(HuntericeRecordsGBDV1
        PUBLIC
            # Apply to the final JUCE VST3 wrapper link, not only the shared-code target.
            $<$<CONFIG:Release>:/OPT:REF>
            $<$<CONFIG:Release>:/OPT:ICF>
    )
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
endif()
