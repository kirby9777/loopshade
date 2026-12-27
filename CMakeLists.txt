cmake_minimum_required(VERSION 3.22)

project(LoopLab VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

include(FetchContent)

# Pin JUCE. 9.0.7 includes audio-file parser hardening, which matters because
# LoopLab loads user-supplied WAV/AIFF/FLAC/MP3/OGG files.
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.7
    GIT_SHALLOW    TRUE
    GIT_CONFIG     advice.detachedHead=false
)
FetchContent_MakeAvailable(JUCE)

add_library(LoopLabCore STATIC
    Source/Engine/Slicer.cpp
    Source/Engine/Variation.cpp
    Source/Engine/LoopEngine.cpp
)
target_include_directories(LoopLabCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)
target_compile_features(LoopLabCore PUBLIC cxx_std_17)

juce_add_plugin(LoopLab
    COMPANY_NAME "LoopLab Audio"
    BUNDLE_ID com.looplabaudio.looplab
    PLUGIN_MANUFACTURER_CODE Llab
    PLUGIN_CODE Ll01
    FORMATS VST3 Standalone
    PRODUCT_NAME "LoopLab"
    PLUGIN_NAME "LoopLab"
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

target_sources(LoopLab
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SampleIO.cpp
        Source/ProjectState.cpp
        Source/UI/LoopLabLookAndFeel.cpp
        Source/UI/WaveformView.cpp
)

target_compile_definitions(LoopLab
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(LoopLab
    PRIVATE
        LoopLabCore
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

option(LOOPLAB_BUILD_TESTS "Build LoopLab unit tests" ON)

if(LOOPLAB_BUILD_TESTS)
    enable_testing()
    add_executable(LoopLabTests
        Tests/TestMain.cpp
        Tests/TestSlicer.cpp
        Tests/TestVariation.cpp
        Tests/TestLoopEngine.cpp
    )
    target_link_libraries(LoopLabTests PRIVATE LoopLabCore)
    add_test(NAME LoopLabTests COMMAND LoopLabTests)
endif()
