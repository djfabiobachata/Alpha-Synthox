juce_add_console_app(AlphaSynthoxTests PRODUCT_NAME "AlphaSynthoxTests")

target_sources(AlphaSynthoxTests PRIVATE
    TestMain.cpp
    ../Source/PluginProcessor.cpp
    ../Source/PluginEditor.cpp
    ../Source/Parameters.cpp
    ../Source/dsp/SynthEngine.cpp
    ../Source/dsp/Effects.cpp
    ../Source/gen/PatchGenerator.cpp
    ../Source/gui/LookAndFeel.cpp
    ../Source/gui/Widgets.cpp
    ../Source/gui/Panels.cpp)

target_include_directories(AlphaSynthoxTests PRIVATE ../Source)

target_compile_definitions(AlphaSynthoxTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_XINPUT=0
    JUCE_MODAL_LOOPS_PERMITTED=0
    JucePlugin_VersionString="test"
    JUCE_STANDALONE_APPLICATION=1
    ALPHA_TEST_BUILD=1)

target_link_libraries(AlphaSynthoxTests PRIVATE
    AlphaSynthoxData
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

if(NOT MSVC)
    target_compile_options(AlphaSynthoxTests PRIVATE -Wno-switch-enum)
endif()
