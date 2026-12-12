cmake_minimum_required(VERSION 3.22)

project(OrganDonor VERSION 1.0.0)

# Build id: date (YYMMDD) plus that day's build number.
# Re-run cmake -S . -B <dir> after bumping or it does not take.
set(OD_BUILD_ID "261212.7")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is not vendored. A local build passes -DJUCE_DIR=<your checkout>; a fresh clone or CI fetches it.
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

# Brokild World FX - the shared rack, compiled in (an instrument carries the rack).
if(NOT DEFINED BWFX_DIR)
    set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../BrokildWorldFX")
endif()
add_subdirectory("${BWFX_DIR}" bwfx)

juce_add_plugin(OrganDonor
    COMPANY_NAME "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE OrDn
    FORMATS VST3 Standalone
    PRODUCT_NAME "Organ Donor"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    # Smart App Control blocks the freshly built vst3_helper.exe; the manifest is optional.
    VST3_AUTO_MANIFEST FALSE
    VST3_CATEGORIES "Instrument" "Synth")

juce_generate_juce_header(OrganDonor)

# The panel's decals. A GLOB is read when CMake configures: re-run cmake -S . -B <dir> after adding one.
file(GLOB OD_DECALS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/decals/*.png")
list(LENGTH OD_DECALS OD_DECAL_COUNT)
message(STATUS "Organ Donor: ${OD_DECAL_COUNT} decals")

juce_add_binary_data(OrganDonorAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        Source/ui/ui.html
        "${BWFX_DIR}/ui/bwfx-rack.js"
        ${OD_DECALS})

set(OD_ENGINE_SOURCES
    Source/Engine.cpp
    Source/Presets.cpp
    Source/od_tonewheel.cpp
    Source/od_combo.cpp
    Source/od_fx.cpp
    Source/od_pipes.cpp)

target_sources(OrganDonor
    PRIVATE
        ${OD_ENGINE_SOURCES}
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

target_compile_definitions(OrganDonor
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        OD_BUILD_ID="${OD_BUILD_ID}")

target_link_libraries(OrganDonor
    PRIVATE
        OrganDonorAssets
        bwfx
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_definitions(OrganDonor PUBLIC _USE_MATH_DEFINES)
endif()

# ---------------------------------------------------------------------------
# The bench: plain C++, the same engine code, no JUCE.
add_executable(odtest test/bench.cpp ${OD_ENGINE_SOURCES})
target_include_directories(odtest PRIVATE Source)
if(MSVC)
    target_compile_options(odtest PRIVATE /fp:precise /wd4244 /wd4305)
    target_compile_definitions(odtest PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS NOMINMAX)
    # every Engine is a local in the bench's main and MSVC gives main one frame for all of them (~330 KB each)
    target_link_options(odtest PRIVATE /STACK:33554432)
endif()

# Every control on every organ moves the sound (owner, 2026-12-12); "one keyboard" lists what a single keyboard cannot reach.
add_executable(odknobs test/knobaudit.cpp ${OD_ENGINE_SOURCES})
target_include_directories(odknobs PRIVATE Source)
if(MSVC)
    target_compile_options(odknobs PRIVATE /fp:precise /wd4244 /wd4305)
    target_compile_definitions(odknobs PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

# The host harness: the REAL wrapper - parameters, buses, MIDI, state - with no DAW, no audio device and no window.
add_executable(odhost test/hosttest.cpp)
target_link_libraries(odhost PRIVATE OrganDonor)
target_include_directories(odhost PRIVATE $<TARGET_PROPERTY:OrganDonor,INCLUDE_DIRECTORIES>)
target_include_directories(odhost PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(odhost PRIVATE $<TARGET_PROPERTY:OrganDonor,COMPILE_DEFINITIONS>)
