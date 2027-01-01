cmake_minimum_required(VERSION 3.22)

# Must be set before project(), otherwise CMake ignores it and targets the build machine's own macOS version.
# Builds are native by default. Release builds pass -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64".
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS version the plugin runs on")

project(Cyberpsychosis VERSION 1.3.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: link the C++ runtime statically so users do not need a separate redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The Windows plugin folder needs administrator rights, so installing is off by default there.
if(WIN32)
    set(install_default OFF)
else()
    set(install_default ON)
endif()
option(CYBERPSYCHOSIS_INSTALL "Copy the plugins to the user's plugin folders after building" ${install_default})

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/libs/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE was not found in libs/JUCE. See 'Build from source' in README.md.")
endif()

add_subdirectory(libs/JUCE)

juce_add_plugin(Cyberpsychosis
    COMPANY_NAME "Asynced Labs"
    BUNDLE_ID com.asyncedlabs.cyberpsychosis
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${CYBERPSYCHOSIS_INSTALL}
    PLUGIN_MANUFACTURER_CODE Vhpl
    PLUGIN_CODE Cypx
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Cyberpsychosis")

juce_generate_juce_header(Cyberpsychosis)

target_sources(Cyberpsychosis PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
    Source/DSP/MidiClips.cpp)

target_include_directories(Cyberpsychosis PRIVATE Source)

target_compile_definitions(Cyberpsychosis PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(Cyberpsychosis PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# ---- offline smoke test (console app)
juce_add_console_app(CyberTest PRODUCT_NAME "CyberTest")
juce_generate_juce_header(CyberTest)
target_sources(CyberTest PRIVATE Test/RenderTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/Presets.cpp Source/DSP/MidiClips.cpp)
target_include_directories(CyberTest PRIVATE Source)
target_compile_definitions(CyberTest PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
    JucePlugin_Name="Cyberpsychosis" JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(CyberTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_audio_formats
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
