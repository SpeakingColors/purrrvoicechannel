cmake_minimum_required(VERSION 3.22)
project(PurrrVoiceChannel VERSION 0.1.10 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Offline tools and tests (no JUCE needed)
add_executable(pvc_render tools/render.cpp)
target_include_directories(pvc_render PRIVATE include)

# Plugin. Pass -DPVC_JUCE_DIR=/path/to/JUCE to use a local JUCE, otherwise JUCE is fetched at build time.
option(PVC_BUILD_PLUGIN "Build the plugin" ON)
if(PVC_BUILD_PLUGIN)
  if(PVC_JUCE_DIR)
    add_subdirectory(${PVC_JUCE_DIR} juce)
  else()
    include(FetchContent)
    FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.16-security GIT_SHALLOW ON)
    FetchContent_MakeAvailable(juce)
  endif()

  juce_add_plugin(PurrrVoiceChannel
    COMPANY_NAME "Studio 87"
    BUNDLE_ID "com.studio87.purrrvoicechannel"
    PLUGIN_MANUFACTURER_CODE Spkc
    PLUGIN_CODE PvcH
    FORMATS VST3 Standalone
    PRODUCT_NAME "Purrr Voice Channel"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx Dynamics EQ
    ICON_BIG assets/icon.png
    COPY_PLUGIN_AFTER_BUILD FALSE)

  juce_add_binary_data(PvcAssets SOURCES assets/ui/faceplate.png assets/ui/faceplate-l.png assets/ui/faceplate-xl.png assets/ui/faceplate-h1.png assets/ui/faceplate-h2.png assets/ui/faceplate-navy.png assets/ui/faceplate-navy-l.png assets/ui/faceplate-navy-xl.png assets/ui/faceplate-navy-h1.png assets/ui/faceplate-navy-h2.png assets/ui/faceplate-soda.png assets/ui/faceplate-soda-l.png assets/ui/faceplate-soda-xl.png assets/ui/faceplate-soda-h1.png assets/ui/faceplate-soda-h2.png assets/wood/wood-left.jpg assets/wood/wood-right.jpg assets/fonts/BarlowCondensed-SemiBold.ttf assets/fonts/BarlowCondensed-Bold.ttf assets/fonts/JetBrainsMono-Regular.ttf)
  target_sources(PurrrVoiceChannel PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp)
  target_include_directories(PurrrVoiceChannel PRIVATE include src)
  target_compile_definitions(PurrrVoiceChannel PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
  target_link_libraries(PurrrVoiceChannel PRIVATE PvcAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# Loads the built VST3 the way a DAW does (JUCE's VST3 host code), opens its window and checks it. Off by default: -DPVC_HOST_TEST=ON
option(PVC_HOST_TEST "Build the VST3 host window test" OFF)
if(PVC_HOST_TEST)
  juce_add_gui_app(pvc_host_test PRODUCT_NAME "pvc_host_test")
  target_sources(pvc_host_test PRIVATE tests/host_window.cpp)
  target_compile_definitions(pvc_host_test PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(pvc_host_test PRIVATE juce::juce_audio_processors juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
