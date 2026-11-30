cmake_minimum_required(VERSION 3.22)
project(ECAudioDaw VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(EC_Audio_Daw
  PRODUCT_NAME "EC Audio Daw"
  COMPANY_NAME "EC Audio"
  BUNDLE_ID "com.ecaudio.daw")

target_sources(EC_Audio_Daw PRIVATE
  Source/Main.cpp
  Source/MainComponent.cpp
  Source/MainComponent.h)

target_compile_definitions(EC_Audio_Daw PRIVATE
  JUCE_PLUGINHOST_AU=1
  JUCE_PLUGINHOST_VST3=1
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:EC_Audio_Daw,JUCE_PRODUCT_NAME>"
  JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:EC_Audio_Daw,JUCE_VERSION>")

target_link_libraries(EC_Audio_Daw PRIVATE
  juce::juce_audio_processors
  juce::juce_audio_utils
  juce::juce_gui_extra
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)
