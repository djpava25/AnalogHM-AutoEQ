cmake_minimum_required(VERSION 3.22)
project(AnalogHMAutoEQ VERSION 0.2.1 LANGUAGES C CXX)
include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(AnalogHMAutoEQ
  COMPANY_NAME "AnalogHM"
  BUNDLE_ID com.analoghm.autoeq
  PLUGIN_MANUFACTURER_CODE AnHM
  PLUGIN_CODE AhEQ
  FORMATS VST3 Standalone
  PRODUCT_NAME "AnalogHM AutoEQ"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)
juce_generate_juce_header(AnalogHMAutoEQ)
target_sources(AnalogHMAutoEQ PRIVATE
  Source/PluginProcessor.cpp Source/PluginProcessor.h
  Source/PluginEditor.cpp Source/PluginEditor.h)
target_compile_features(AnalogHMAutoEQ PRIVATE cxx_std_17)
target_compile_definitions(AnalogHMAutoEQ PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(AnalogHMAutoEQ PRIVATE
  juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags
         juce::juce_recommended_lto_flags
         juce::juce_recommended_warning_flags)

include(CTest)
if(BUILD_TESTING)
  add_executable(autoeq_dsp_tests Tests/DspTests.cpp)
  target_compile_features(autoeq_dsp_tests PRIVATE cxx_std_17)
  add_test(NAME autoeq_dsp COMMAND autoeq_dsp_tests)
endif()
