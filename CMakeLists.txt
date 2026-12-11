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
        assets/skins/legacy/08a820fc79158054746f1126e5e61c6c.jpg
        assets/skins/legacy/0cd44c88aec7a54237a2d8db14fb6207.jpg
        assets/skins/legacy/0ff4ae6b71b4974c4d99f2e39942544b.jpg
        assets/skins/legacy/10f63a9b42612201c588e736003883ed.jpg
        assets/skins/legacy/1364b4049517aa1f927f74786593a616.jpg
        assets/skins/legacy/19bbee7d8524a2f9ff71b7febfc66006.jpg
        assets/skins/legacy/200b5993857bfd700872acc40171624f.jpg
        assets/skins/legacy/2c5ec09337235e3ab07aac7e4514f2eb.jpg
        assets/skins/legacy/312aef71d722d085349ae6d37c02ea75.jpg
        assets/skins/legacy/3cca208286e6af663a973c5d8b116a94.jpg
        assets/skins/legacy/3d1510c86574ab238bee223436e38a62.jpg
        assets/skins/legacy/3d39d80a46d36fbab066dd5b5d895fb2.jpg
        assets/skins/legacy/3ed39890c50493ef41660ea8fe2ccb76.jpg
        assets/skins/legacy/52700343d80f64f92e3bb0ef14732a1e.jpg
        assets/skins/legacy/532e9df350e4a048b3463551e3d78dc7.jpg
        assets/skins/legacy/6a4c495661d6041d3e8719b7bf965802.jpg
        assets/skins/legacy/6b30cef178658f831a8550603206e75a.jpg
        assets/skins/legacy/73715aab40b5db6910a26f16e44cafba.jpg
        assets/skins/legacy/7de2432e60623f6c4e9795a869259723.jpg
        assets/skins/legacy/7eb837b4cc3b5626521c3b763cde8abd.jpg
        assets/skins/legacy/80dc44bd930febe4474161fd0af6a909.jpg
        assets/skins/legacy/8a4addf89d6629d22bd6314284c5cac7.jpg
        assets/skins/legacy/9dbdf7d6aa56b8dc987b7cfe1d38af16.jpg
        assets/skins/legacy/9e90b5d8f8799d8166bdff8215ed9763.jpg
        assets/skins/legacy/a4de25b2c11b26762a793951f81c4f1d.jpg
        assets/skins/legacy/a9d01a78be0bd1cfd0e8a00ec7840186.jpg
        assets/skins/legacy/aade6bb2ec10a595994a0802953ae21c.jpg
        assets/skins/legacy/ad4c82f134465ddefcbc4c2ab2ca963a.jpg
        assets/skins/legacy/b25c4fd0bce33a827183f94f94976cdd.jpg
        assets/skins/legacy/b27012f6cc56394d7fa2bbb8dffd21ec.jpg
        assets/skins/legacy/b322396ddf7094ee0c5ad4127c3372f2.jpg
        assets/skins/legacy/c2626abc280936aa6072a743353bd6e6.jpg
        assets/skins/legacy/d142abab1082b92b23bc9b6b075efb2f.jpg
        assets/skins/legacy/d4da317814bb24824b22df08e6b2bf14.jpg
        assets/skins/legacy/d6520215b83965483a2cd3820f88a123.jpg
        assets/skins/legacy/d66b08121c1f6343931c29767e09b0a9.jpg
        assets/skins/legacy/d7e88b6050414d117a1168a0d4af97dc.jpg
        assets/skins/legacy/dbc9be59f2308b64f6eedfeb7a88d7d2.jpg
        assets/skins/legacy/e8ca7c6f51eb137988299f663bf36b1a.jpg
        assets/skins/legacy/f8e777ed2de4a28e9487e64bd67a3768.jpg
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
