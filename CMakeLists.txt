cmake_minimum_required(VERSION 3.22)
project(AIMusicProducer VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW ON
)
FetchContent_MakeAvailable(JUCE)

# This product is a Channel Rack instrument/generator, not a Mixer insert effect.
juce_add_plugin(AIMP
  FORMATS VST3 Standalone
  PRODUCT_NAME "AI Music Producer"
  PLUGIN_MANUFACTURER_CODE Aimp
  PLUGIN_CODE Aim2
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  VST3_CATEGORIES Instrument Synth
)

target_sources(AIMP PRIVATE Source/Plugin.cpp)
target_compile_definitions(AIMP PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
)
if(MSVC)
  target_compile_options(AIMP PUBLIC /utf-8)
endif()
target_link_libraries(AIMP PRIVATE
  juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags
)
