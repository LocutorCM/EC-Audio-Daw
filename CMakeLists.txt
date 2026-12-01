cmake_minimum_required(VERSION 3.22)
project(ECAudioDaw VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version (overridden per architecture in CI)")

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

juce_generate_juce_header(EC_Audio_Daw)

target_sources(EC_Audio_Daw PRIVATE
  Source/Main.cpp
  Source/VisualReferenceComponent.cpp
  Source/VisualReferenceComponent.h)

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
  juce::juce_dsp
  juce::juce_gui_extra
  juce::juce_recommended_config_flags
  juce::juce_recommended_lto_flags
  juce::juce_recommended_warning_flags)

# Each EC native effect is built as a real AU and VST3 plug-in bundle.
function(add_ec_native_plugin target product plugin_code)
  juce_add_plugin(${target}
    COMPANY_NAME "EC Audio"
    BUNDLE_ID "com.ecaudio.plugins.${target}"
    PLUGIN_MANUFACTURER_CODE ECAU
    PLUGIN_CODE ${plugin_code}
    FORMATS AU VST3
    PRODUCT_NAME "${product}"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  juce_generate_juce_header(${target})
  target_sources(${target} PRIVATE
    Source/ECNativeVocalProcessor.cpp
    Source/ECNativeVocalProcessor.h)
  target_compile_definitions(${target} PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)
  target_link_libraries(${target} PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
endfunction()

add_ec_native_plugin(EC_Equalizer "EC Equalizer" ECEQ)
add_ec_native_plugin(EC_Compressor "EC Compressor" ECCP)
add_ec_native_plugin(EC_DeEsser "EC De-Esser" ECDE)
add_ec_native_plugin(EC_Saturator "EC Saturator" ECST)
add_ec_native_plugin(EC_Reverb "EC Reverb" ECRV)
add_ec_native_plugin(EC_Delay "EC Delay" ECDL)
