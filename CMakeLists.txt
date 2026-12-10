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
juce_add_binary_data(GBDVArtistSkinAssets
    SOURCES
        assets/skins/skin-library.json
        assets/skins/inbox/1.jpg
        assets/skins/inbox/2.jpg
        assets/skins/inbox/3.png
        assets/skins/inbox/4.png
        assets/skins/inbox/5.png
        assets/skins/inbox/6.png
        assets/skins/inbox/7.jpg
        assets/skins/inbox/8.jpg
        assets/skins/inbox/9.jpg
        assets/skins/inbox/10.jpg
        assets/skins/inbox/11.jpg
        assets/skins/inbox/12.jpg
        assets/skins/inbox/13.jpg
        assets/skins/inbox/14.jpg
        assets/skins/inbox/15.jpg
        assets/skins/inbox/16.jpg
        assets/skins/inbox/17.jpg
        assets/skins/inbox/18.jpg
        assets/skins/inbox/19.jpg
        assets/skins/inbox/20.jpg
        assets/skins/inbox/21.jpg
        assets/skins/inbox/22.jpg
        assets/skins/inbox/23.jpg
        assets/skins/inbox/24.jpg
        assets/skins/inbox/25.jpg
        assets/skins/inbox/26.jpg
        assets/skins/inbox/27.jpg
        assets/skins/inbox/28.jpg
        assets/skins/inbox/29.jpg
        assets/skins/inbox/30.jpg
        assets/skins/inbox/31.jpg
        assets/skins/inbox/32.jpg
        assets/skins/inbox/33.jpg
        assets/skins/inbox/34.jpg
        assets/skins/inbox/35.jpg
        assets/skins/inbox/36.jpg
        assets/skins/inbox/37.jpg
        assets/skins/inbox/38.jpg
        assets/skins/inbox/39.jpg
        assets/skins/inbox/40.jpg
        assets/skins/inbox/41.jpg
        assets/skins/inbox/42.jpg
        assets/skins/inbox/43.jpg
        assets/skins/inbox/44.jpg
        assets/skins/inbox/45.jpg
        assets/skins/inbox/46.jpg
        assets/skins/inbox/47.jpg
        assets/skins/inbox/48.jpg
        assets/skins/inbox/49.jpg
        assets/skins/inbox/50.jpg
        assets/skins/inbox/51.jpg
        assets/skins/inbox/52.jpg
        assets/skins/inbox/53.jpg
        assets/skins/inbox/54.jpg
        assets/skins/inbox/55.jpg
        assets/skins/inbox/56.jpg
        assets/skins/inbox/57.jpg
        assets/skins/inbox/58.jpg
        assets/skins/inbox/59.jpg
        assets/skins/inbox/60.jpg
        assets/skins/inbox/61.jpg
        assets/skins/inbox/62.jpg
        assets/skins/inbox/63.jpg
        assets/skins/inbox/64.jpg
        assets/skins/inbox/65.jpg
        assets/skins/inbox/66.jpg
        assets/skins/inbox/67.jpg
        assets/skins/inbox/68.jpg
        assets/skins/inbox/69.jpg
        assets/skins/inbox/70.jpg
        assets/skins/inbox/71.jpg
        assets/skins/inbox/72.jpg
        assets/skins/inbox/73.jpg
        assets/skins/inbox/74.jpg
        assets/skins/inbox/75.jpg
        assets/skins/inbox/76.jpg
        assets/skins/inbox/77.jpg
        assets/skins/inbox/78.jpg
        assets/skins/inbox/79.jpg
        assets/skins/inbox/80.jpg
        assets/skins/inbox/81.jpg
        assets/skins/inbox/82.jpg
        assets/skins/inbox/83.jpg
        assets/skins/inbox/84.jpg
        assets/skins/inbox/85.jpg
        assets/skins/inbox/86.jpg
        assets/skins/inbox/87.jpg
        assets/skins/inbox/88.jpg
        assets/skins/inbox/89.jpg
        assets/skins/inbox/90.jpg
        assets/skins/inbox/91.jpg
        assets/skins/inbox/92.jpg
        assets/skins/inbox/93.jpg
        assets/skins/inbox/94.jpg
        assets/skins/inbox/95.jpg
        assets/skins/inbox/96.jpg
        assets/skins/inbox/97.jpg
        assets/skins/inbox/98.jpg
        assets/skins/inbox/99.jpg
        assets/skins/inbox/100.jpg
        assets/skins/inbox/101.jpg
        assets/skins/inbox/102.jpg
        assets/skins/inbox/103.jpg
        assets/skins/inbox/104.jpg
        assets/skins/inbox/105.jpg
        assets/skins/inbox/106.jpg
        assets/skins/inbox/107.jpg
        assets/skins/inbox/108.jpg
        assets/skins/inbox/109.jpg
        assets/skins/inbox/110.jpg
        assets/skins/inbox/111.jpg
        assets/skins/inbox/112.jpg
        assets/skins/inbox/113.jpg
        assets/skins/inbox/114.jpg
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
endif()
