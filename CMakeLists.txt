cmake_minimum_required(VERSION 3.22)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" ALPHA_VERSION LIMIT_COUNT 1)

# Universal binary (Apple Silicon + Intel) and a sensible minimum macOS version
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

# Static MSVC runtime: users never need to install a Visual C++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(AlphaSynthox VERSION ${ALPHA_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ALPHA_BUILD_TESTS "Build the headless test / benchmark tool" OFF)
set(ALPHA_JUCE_PATH "" CACHE PATH "Optional path to a local JUCE checkout")

if(ALPHA_JUCE_PATH)
    add_subdirectory(${ALPHA_JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(AlphaSynthox
    PRODUCT_NAME "Alpha Synthox"
    VERSION ${ALPHA_VERSION}
    COMPANY_NAME "Alpha Synthox"
    COMPANY_WEBSITE "https://github.com/djfabiobachata/Alpha-Synthox"
    BUNDLE_ID com.alphasynthox.synth
    PLUGIN_MANUFACTURER_CODE Alsx
    PLUGIN_CODE Asx1
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    DESCRIPTION "Genre-driven generative synthesizer")

juce_add_binary_data(AlphaSynthoxData SOURCES
    Resources/Fonts/Orbitron.ttf
    Resources/Fonts/BarlowSC-SemiBold.ttf
    Resources/Fonts/BarlowSC-Bold.ttf)

if(NOT MSVC)
    target_compile_options(AlphaSynthoxData PRIVATE -fPIC)
    target_compile_options(AlphaSynthox PRIVATE -Wno-switch-enum)
endif()

target_sources(AlphaSynthox PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Parameters.cpp
    Source/dsp/SynthEngine.cpp
    Source/dsp/Effects.cpp
    Source/gen/PatchGenerator.cpp
    Source/gui/LookAndFeel.cpp
    Source/gui/Widgets.cpp
    Source/gui/Panels.cpp)

target_include_directories(AlphaSynthox PRIVATE Source)

target_compile_definitions(AlphaSynthox PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_USE_XINPUT=0
    JUCE_MODAL_LOOPS_PERMITTED=0
    JUCE_SILENCE_XCODE_15_LINKER_WARNING=1)

target_link_libraries(AlphaSynthox
    PRIVATE
        AlphaSynthoxData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(ALPHA_BUILD_TESTS)
    add_subdirectory(Tests)
endif()
