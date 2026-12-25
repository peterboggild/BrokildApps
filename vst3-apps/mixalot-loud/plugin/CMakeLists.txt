# MIXALOT: LOUD - the last plug-in on the master: Match EQ (the colour of a
# reference) and a true-peak maximiser. VST3 + Standalone.
#
#   cmake -S . -B <build> -A x64 -DJUCE_DIR=<path to JUCE>
#   cmake --build <build> --config Release
#
# engine/ is Spor's own sound code (its Finaliser), COPIED by Spor's
# tools/sync-loud.mjs: change it there. Its bench is there too (dsp/tests).

cmake_minimum_required(VERSION 3.22)

# The build id goes on the face of the plugin. Bump it AND re-run
# cmake -S . -B <dir>, or it does not take.
set(ML_BUILD_ID "261225.1")
project(MixalotLoud VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(DEFINED JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.13
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(MixalotLoud
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              MxLo
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Mixalot Loud"
    PLUGIN_NAME              "Mixalot: Loud"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "Dynamics" "Mastering")

include("${CMAKE_CURRENT_SOURCE_DIR}/../../machine-art/machine-art.cmake")

juce_generate_juce_header(MixalotLoud)
brokild_add_machine_art(MixalotLoud)

target_sources(MixalotLoud PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/LoudLook.cpp)
target_include_directories(MixalotLoud PUBLIC engine)

target_compile_definitions(MixalotLoud PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    ML_BUILD_ID="${ML_BUILD_ID}")

target_link_libraries(MixalotLoud
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

if(MSVC)
    target_compile_definitions(MixalotLoud PUBLIC _USE_MATH_DEFINES NOMINMAX)
endif()

# mlhost: the REAL wrapper (parameters, buses, latency, state, learning) with no
# DAW and no window. mlshot: the panel to PNGs, and its layout measured.
foreach(t host shot)
    add_executable(ml${t} test/${t}test.cpp)
    target_link_libraries(ml${t} PRIVATE MixalotLoud)
    target_include_directories(ml${t} PRIVATE $<TARGET_PROPERTY:MixalotLoud,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ml${t} PRIVATE $<TARGET_PROPERTY:MixalotLoud,COMPILE_DEFINITIONS>)
endforeach()
