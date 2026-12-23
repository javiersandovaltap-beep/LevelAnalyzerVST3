cmake_minimum_required(VERSION 3.22)
project(LevelAnalyzerVST3 VERSION 0.1.0)

enable_testing()

set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
add_subdirectory(C:/SDKs/JUCE JUCE)

juce_add_plugin(LevelAnalyzerVST3
    COMPANY_NAME "JavierSandoval"
    PLUGIN_MANUFACTURER_CODE Jsav
    PLUGIN_CODE Lvan
    FORMATS VST3 Standalone
    PRODUCT_NAME "LevelAnalyzer"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Analyzer
    VST3_AUTO_MANIFEST TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_COPY_DIR "C:/Users/HP/VST3_Dev")

target_sources(LevelAnalyzerVST3 PRIVATE
    src/PluginProcessor.cpp
    src/PluginProcessor.h
    src/PeakRmsDetector.cpp
    src/PeakRmsDetector.h
    src/BiquadFilter.cpp
    src/BiquadFilter.h
    src/PluginEditor.cpp
    src/PluginEditor.h)

target_compile_features(LevelAnalyzerVST3 PRIVATE cxx_std_20)

target_compile_definitions(LevelAnalyzerVST3 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(LevelAnalyzerVST3
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

add_executable(LevelAnalyzerTests tests/test_peak_rms.cpp)
target_compile_features(LevelAnalyzerTests PRIVATE cxx_std_20)
target_link_libraries(LevelAnalyzerTests PRIVATE LevelAnalyzerVST3 juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
add_test(NAME PeakRmsValidation COMMAND LevelAnalyzerTests)

add_executable(LevelAnalyzerBiquadTests tests/test_biquad.cpp)
target_compile_features(LevelAnalyzerBiquadTests PRIVATE cxx_std_20)
target_link_libraries(LevelAnalyzerBiquadTests PRIVATE LevelAnalyzerVST3 juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
add_test(NAME BiquadValidation COMMAND LevelAnalyzerBiquadTests)