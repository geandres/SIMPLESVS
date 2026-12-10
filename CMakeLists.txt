cmake_minimum_required(VERSION 3.25)
project(SIMPLESVS VERSION 0.1.0 LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE
  GIT_SUBMODULES_RECURSE TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SIMPLESVS
  COMPANY_NAME "SIMPLESVS"
  BUNDLE_ID "com.geandres.simplesvs"
  PLUGIN_MANUFACTURER_CODE GAnd
  PLUGIN_CODE SmVs
  PRODUCT_NAME "SIMPLESVS"
  FORMATS VST3 Standalone
  VST3_CATEGORIES "Tools" "Analyzer"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(SIMPLESVS)

target_sources(SIMPLESVS PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/StageWindow.cpp
  Source/Lyrics.cpp)
target_compile_features(SIMPLESVS PRIVATE cxx_std_17)
target_compile_definitions(SIMPLESVS PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(SIMPLESVS PRIVATE
  juce::juce_audio_utils
  juce::juce_audio_processors
  juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags
         juce::juce_recommended_lto_flags
         juce::juce_recommended_warning_flags)
