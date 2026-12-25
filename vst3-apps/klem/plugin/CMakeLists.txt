# KLEM - a compressor with character, in the manner of the Distressor: input into a
# fixed threshold, ratios with a knee and a release of their own, colour that grows
# with the compression. VST3 + Standalone.
#
#   cmake -S . -B <build> -A x64 -DJUCE_DIR=<path to JUCE>
#   cmake --build <build> --config Release
#
# engine/ is COPIED from Spor by its tools/sync-klem.mjs: change it there. Its
# bench is there too (dsp/tests/klem_test.cpp).

cmake_minimum_required(VERSION 3.22)

# The build id goes on the face of the plugin. Bump it AND re-run
# cmake -S . -B <dir>, or it does not take.
set(KL_BUILD_ID "261225.1")
project(Klem VERSION 1.0.0 LANGUAGES C CXX)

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

juce_add_plugin(Klem
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              Klm1
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Klem"
    PLUGIN_NAME              "Klem"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "Dynamics")

include("${CMAKE_CURRENT_SOURCE_DIR}/../../machine-art/machine-art.cmake")

juce_generate_juce_header(Klem)
brokild_add_machine_art(Klem)

target_sources(Klem PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/KlemLook.cpp)
target_include_directories(Klem PUBLIC engine)

target_compile_definitions(Klem PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_MP3AUDIOFORMAT=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    KL_BUILD_ID="${KL_BUILD_ID}")

target_link_libraries(Klem
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

if(MSVC)
    target_compile_definitions(Klem PUBLIC _USE_MATH_DEFINES NOMINMAX)
endif()

# klhost: the REAL wrapper (parameters, buses, latency, state, presets) with no
# DAW and no window. klshot: the panel to PNGs, and its layout measured.
# klrender: listening files, before and after.
foreach(t host shot render)
    add_executable(kl${t} test/${t}test.cpp)
    target_link_libraries(kl${t} PRIVATE Klem)
    target_include_directories(kl${t} PRIVATE $<TARGET_PROPERTY:Klem,INCLUDE_DIRECTORIES>)
    target_compile_definitions(kl${t} PRIVATE $<TARGET_PROPERTY:Klem,COMPILE_DEFINITIONS>)
endforeach()
