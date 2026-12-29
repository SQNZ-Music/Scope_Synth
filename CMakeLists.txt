cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
file(STRINGS VERSION SCOPE_VERSION)
project(ScopeSynth VERSION ${SCOPE_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # keine Zusatzinstallation unter Windows
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(JUCE_DIR "${CMAKE_SOURCE_DIR}/JUCE" CACHE PATH "Eigener JUCE-Ordner, sonst wird JUCE geladen")
if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)
endif()

set(FORMATE VST3 Standalone)
if(APPLE)
  list(APPEND FORMATE AU)
endif()
juce_add_plugin(ScopeSynth
  COMPANY_NAME "SQNZ Music" BUNDLE_ID com.sqnzmusic.scopesynth
  PLUGIN_MANUFACTURER_CODE Sqnz PLUGIN_CODE Scp1
  FORMATS ${FORMATE} PRODUCT_NAME "Scope Synth"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  MICROPHONE_PERMISSION_ENABLED TRUE MICROPHONE_PERMISSION_TEXT "Audio kann die Klangkoerper anregen."
  VST3_CATEGORIES Instrument Synth AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(ScopeDaten HEADER_NAME ScopeDaten.h NAMESPACE ScopeDaten SOURCES
  Fonts/InstrumentSans_500Medium.ttf Fonts/InstrumentSans_700Bold.ttf Fonts/Unbounded_600SemiBold.ttf)
set_target_properties(ScopeDaten PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_sources(ScopeSynth PRIVATE Source/Plugin.cpp Source/Oberflaeche.cpp)
target_compile_definitions(ScopeSynth PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
if(MSVC)
  target_compile_options(ScopeSynth PRIVATE /utf-8)
else()
  target_compile_options(ScopeSynth PRIVATE $<$<CONFIG:Release>:-O3>)
endif()
target_link_libraries(ScopeSynth PRIVATE ScopeDaten juce::juce_audio_utils juce::juce_audio_formats
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(SCOPE_TESTS)
  target_compile_definitions(ScopeSynth PUBLIC JUCE_MODAL_LOOPS_PERMITTED=1)
  add_executable(KlangTest Tests/klang_test.cpp)
  juce_add_console_app(PluginTest PRODUCT_NAME PluginTest)
  target_sources(PluginTest PRIVATE Tests/plugin_test.cpp)
  target_link_libraries(PluginTest PRIVATE ScopeSynth juce::juce_audio_utils juce::juce_audio_formats)
endif()
