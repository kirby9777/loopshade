cmake_minimum_required(VERSION 3.22)

project(Loopshade VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

include(FetchContent)

# Pin JUCE. 9.0.7 includes audio-file parser hardening, which matters because
# Loopshade loads user-supplied WAV/AIFF/FLAC/MP3/OGG files.
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.7
    GIT_SHALLOW    TRUE
    GIT_CONFIG     advice.detachedHead=false
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(LoopshadeFonts
    HEADER_NAME LoopshadeFonts.h
    NAMESPACE LoopshadeFonts
    SOURCES
        Resources/Fonts/Michroma-Regular.ttf
        Resources/Fonts/Orbitron-Variable.ttf
        Resources/Fonts/Inter-Medium.ttf
        Resources/Fonts/Inter-SemiBold.ttf
        Resources/Fonts/JetBrainsMono-Regular.ttf
)

add_library(LoopshadeCore STATIC
    Source/Engine/Slicer.cpp
    Source/Engine/Variation.cpp
    Source/Engine/LoopEngine.cpp
)
target_include_directories(LoopshadeCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)
target_compile_features(LoopshadeCore PUBLIC cxx_std_17)

juce_add_plugin(Loopshade
    COMPANY_NAME "Loopshade"
    BUNDLE_ID com.loopshade.loopshade
    PLUGIN_MANUFACTURER_CODE Lshd
    PLUGIN_CODE Lsh1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Loopshade"
    PLUGIN_NAME "Loopshade"
    DESCRIPTION "Slice samples into tempo-synced loops and generate variations"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Sampler
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

target_sources(Loopshade
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SampleIO.cpp
        Source/ProjectState.cpp
        Source/UI/ShadeLookAndFeel.cpp
        Source/UI/WaveformView.cpp
)

target_compile_definitions(Loopshade
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(Loopshade
    PRIVATE
        LoopshadeCore
        LoopshadeFonts
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

option(LOOPSHADE_BUILD_TESTS "Build Loopshade unit tests" ON)

if(LOOPSHADE_BUILD_TESTS)
    enable_testing()
    add_executable(LoopshadeTests
        Tests/TestMain.cpp
        Tests/TestSlicer.cpp
        Tests/TestVariation.cpp
        Tests/TestLoopEngine.cpp
    )
    target_link_libraries(LoopshadeTests PRIVATE LoopshadeCore)
    add_test(NAME LoopshadeTests COMMAND LoopshadeTests)
endif()
