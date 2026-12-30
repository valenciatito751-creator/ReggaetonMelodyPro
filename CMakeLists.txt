cmake_minimum_required(VERSION 3.22)
project(ReggaetonMelodyPro VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  add_compile_options(/utf-8)   # textos en español correctos en Windows
endif()

# JUCE: usa una copia local (-DJUCE_DIR=ruta) o la descarga automáticamente.
if(DEFINED JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(SOURCES
  Source/Core/MelodyGenerator.cpp Source/Core/Transforms.cpp Source/Core/Analyzer.cpp
  Source/Core/MidiIO.cpp Source/DSP/Effects.cpp Source/Presets.cpp
  Source/PluginProcessor.cpp Source/UI/PianoRoll.cpp Source/UI/Pages.cpp Source/UI/PluginEditor.cpp)

function(rmp_plugin target name code synth category formats)
  juce_add_plugin(${target}
    COMPANY_NAME "VM Music" PLUGIN_MANUFACTURER_CODE Vmmu PLUGIN_CODE ${code}
    PRODUCT_NAME "${name}" FORMATS ${formats} VST3_CATEGORIES ${category}
    IS_SYNTH ${synth} NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(${target} PRIVATE ${SOURCES})
  target_compile_definitions(${target} PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1 JUCE_DISPLAY_SPLASH_SCREEN=0)
  target_link_libraries(${target} PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endfunction()

# Instrumento (aplicación independiente + VST3) y versión efecto para el mixer de FL Studio.
rmp_plugin(RMP "Reggaeton Melody Pro" Rmp1 TRUE "Instrument" "VST3;Standalone")
rmp_plugin(RMPFX "Reggaeton Melody Pro FX" Rmfx FALSE "Fx" "VST3")

juce_add_console_app(RMPTests)
target_sources(RMPTests PRIVATE tests/CoreTests.cpp Source/Core/MelodyGenerator.cpp
  Source/Core/Transforms.cpp Source/Core/Analyzer.cpp Source/Core/MidiIO.cpp Source/DSP/Effects.cpp)
target_compile_definitions(RMPTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(RMPTests PRIVATE juce::juce_audio_basics juce::juce_dsp juce::juce_core)
juce_add_console_app(RMPProcessorTests)
target_sources(RMPProcessorTests PRIVATE tests/ProcessorTests.cpp)
target_link_libraries(RMPProcessorTests PRIVATE RMP juce::juce_audio_utils juce::juce_dsp)
target_compile_definitions(RMPProcessorTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)

enable_testing()
add_test(NAME motores COMMAND RMPTests)
add_test(NAME procesador COMMAND RMPProcessorTests)
