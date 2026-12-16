cmake_minimum_required(VERSION 3.22)

project(OpenProEQ VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
include(CTest)

option(OPENPROEQ_BUILD_TESTS "Build OpenProEQ DSP unit tests" ON)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# Shared DSP & Pedagogical core library (testable headless)
add_library(OpenProEQ_Core STATIC
    Source/DSP/BiquadFilter.cpp
    Source/DSP/EQBand.cpp
    Source/DSP/EQProcessor.cpp
    Source/DSP/SpectrumAnalyzer.cpp
    Source/Pedagogy/PedagogicalDatabase.cpp
)

set_target_properties(OpenProEQ_Core PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(OpenProEQ_Core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_link_libraries(OpenProEQ_Core PUBLIC
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
)

target_compile_definitions(OpenProEQ_Core PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

# VST3 & Standalone Plugin
juce_add_binary_data(DonKeyEQ_Assets
    SOURCES
        assets/don-key-audio-logo.png
        assets/don-key-audio-mark.png
        assets/fonts/Montserrat-Bold.ttf
        assets/fonts/Inter-Regular.ttf
        assets/fonts/Inter-SemiBold.ttf
)

juce_add_plugin(OpenProEQ
    COMPANY_NAME "Don - Key Audio"
    BUNDLE_ID "com.donkeyaudio.DonKeyEQ"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE DnKy
    PLUGIN_CODE Dkeq
    FORMATS VST3 Standalone
    VST3_CATEGORIES "Fx" "EQ"
    PRODUCT_NAME "Don - Key EQ"
)

target_sources(OpenProEQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/UI/OpenProEQLookAndFeel.cpp
    Source/UI/SpectrumEQCanvas.cpp
    Source/UI/BandControlsBar.cpp
    Source/UI/TopToolbar.cpp
    Source/UI/PedagogicalPanel.cpp
    Source/UI/CreditsOverlay.cpp
)

target_link_libraries(OpenProEQ PRIVATE
    OpenProEQ_Core
    DonKeyEQ_Assets
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    $<$<NOT:$<PLATFORM_ID:Darwin>>:juce::juce_recommended_lto_flags>
    juce::juce_recommended_warning_flags
)

if(OPENPROEQ_BUILD_TESTS)
    add_executable(OpenProEQ_Tests
        Tests/DSPTests.cpp
    )
    target_link_libraries(OpenProEQ_Tests PRIVATE
        OpenProEQ_Core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )
    add_test(NAME OpenProEQ_DSP_Tests COMMAND OpenProEQ_Tests)
endif()
