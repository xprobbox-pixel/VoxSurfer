cmake_minimum_required(VERSION 3.22)
project(VoxSurfer VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS")
  # Keep SDK availability definitions consistent when libc++ precedes JUCE.
  # Some Command Line Tools/SDK combinations otherwise omit legacy macros.
  add_compile_options(-include AvailabilityMacros.h)
endif()
include(CTest)
option(VOXSURFER_BUILD_PLUGIN "Build native plugin and standalone" ON)
if(BUILD_TESTING)
  add_executable(VoxSurferTests tests/RiderEngineTests.cpp)
  target_include_directories(VoxSurferTests PRIVATE Source)
  add_test(NAME RiderEngine COMMAND VoxSurferTests)
endif()
if(NOT VOXSURFER_BUILD_PLUGIN)
  return()
endif()
include(FetchContent)
FetchContent_Declare(JUCE
  URL https://github.com/juce-framework/JUCE/archive/refs/tags/8.0.12.tar.gz
  URL_HASH SHA256=dec1a8baee5aaec4502b717a421b850e257ab7e9c2efd03766185ec1957cf102
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)
set(VOXSURFER_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND VOXSURFER_FORMATS AU)
endif()
juce_add_binary_data(VoxSurferAssets SOURCES Assets/Inter-Regular.ttf Assets/Inter-Bold.ttf Assets/VoxSurfer-logo.png)
juce_add_plugin(VoxSurfer
  COMPANY_NAME "VoxSurfer"
  BUNDLE_ID "audio.voxsurfer.plugin"
  PLUGIN_MANUFACTURER_CODE VxSf
  PLUGIN_CODE VxSr
  PRODUCT_NAME "VoxSurfer"
  DESCRIPTION "Automatic vocal level riding"
  FORMATS ${VOXSURFER_FORMATS}
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Fx Dynamics
  MICROPHONE_PERMISSION_ENABLED TRUE
  MICROPHONE_PERMISSION_TEXT "VoxSurfer needs audio input to ride your vocal level.")
target_sources(VoxSurfer PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(VoxSurfer PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(VoxSurfer PRIVATE VoxSurferAssets juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
juce_add_gui_app(VoxSurferPreview PRODUCT_NAME "VoxSurfer Preview")
set_target_properties(VoxSurferPreview PROPERTIES WIN32_EXECUTABLE FALSE)
target_sources(VoxSurferPreview PRIVATE tests/Preview.cpp)
target_link_libraries(VoxSurferPreview PRIVATE VoxSurfer juce::juce_audio_utils)
target_include_directories(VoxSurferPreview PRIVATE Source)
if(BUILD_TESTING)
  add_test(NAME PluginIntegration COMMAND VoxSurferPreview --test-only)
endif()
