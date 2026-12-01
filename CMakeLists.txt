# © 2026 Danvion Michael Grant — all rights reserved
cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")

project(HarmonyForge VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(HF_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND HF_FORMATS AU)
endif()

juce_add_plugin(HarmonyForge
    PRODUCT_NAME "Harmony Forge"
    COMPANY_NAME "Danvion Michael Grant"
    COMPANY_COPYRIGHT "Copyright (c) 2026 Danvion Michael Grant - all rights reserved"
    BUNDLE_ID com.dmgrant.harmonyforge
    PLUGIN_MANUFACTURER_CODE Dmgr
    PLUGIN_CODE Hfrg
    FORMATS ${HF_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_MusicEffect
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(HarmonyForgeAssets SOURCES Assets/background.jpg)

set(HF_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_sources(HarmonyForge PRIVATE ${HF_SOURCES})

target_compile_definitions(HarmonyForge PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(HarmonyForge
    PRIVATE
        HarmonyForgeAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ------------------------------------------------------------------ tests (optional)
option(BUILD_HOST_TEST "Build the engine unit test and the host test" OFF)
if(BUILD_HOST_TEST)
    add_executable(HarmonyForgeEngineTest Tests/EngineTest.cpp)

    juce_add_console_app(HarmonyForgeHostTest PRODUCT_NAME "HarmonyForgeHostTest")
    target_sources(HarmonyForgeHostTest PRIVATE Tests/HostTest.cpp ${HF_SOURCES})
    target_compile_definitions(HarmonyForgeHostTest PRIVATE
        JucePlugin_Name="Harmony Forge"
        JUCE_STANDALONE_APPLICATION=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(HarmonyForgeHostTest PRIVATE
        HarmonyForgeAssets
        juce::juce_audio_utils
        juce::juce_recommended_config_flags)
endif()
