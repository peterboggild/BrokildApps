cmake_minimum_required(VERSION 3.22)

project(PocketDimension VERSION 1.0.0)

# Build id: date (YYMMDD) plus that day's build number.  Re-run cmake -S . -B <dir> after changing it.
set(PD_BUILD_ID "270101.6")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is not vendored.  A local build passes -DJUCE_DIR=<checkout>; a fresh clone or CI fetches it.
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

# Brokild World FX - the shared rack, compiled in.
if(NOT DEFINED BWFX_DIR)
    set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../BrokildWorldFX")
endif()
add_subdirectory("${BWFX_DIR}" bwfx)

juce_add_plugin(PocketDimension
    COMPANY_NAME "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE PkDm
    FORMATS VST3 Standalone
    PRODUCT_NAME "Pocket Dimension"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    # The manifest step runs a freshly built, unsigned helper, which Windows may refuse after the DLL is already good.
    # The file is optional.
    VST3_AUTO_MANIFEST FALSE
    # both written by tools/make-marks.js from the panel's own drawing
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/marks/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/marks/icon-small.png"
    VST3_CATEGORIES "Instrument" "Synth")

juce_generate_juce_header(PocketDimension)

# Pictures that replace drawn parts of the panel (docs/PANEL-PARTS.md): <part name>.png in Source/ui/decals.
file(GLOB PD_DECALS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/decals/*.png")
file(GLOB PD_BOOKS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/books/*.webp")
list(LENGTH PD_DECALS PD_DECAL_COUNT)
message(STATUS "Pocket Dimension: ${PD_DECAL_COUNT} decals")

juce_add_binary_data(PocketDimensionAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        Source/ui/ui.html
        Source/ui/skins.js
        Source/ui/light.js
        Source/ui/fractal.js
        Source/ui/dance.js
        Source/ui/marks/name.png
        Source/ui/da.js
        "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/panel-lang.js"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/mutate.js"
        "${BWFX_DIR}/ui/bwfx-rack.js"
        ${PD_DECALS} ${PD_BOOKS})

# The engine is plain C++ and is built here exactly as the bench builds it.
add_library(pdengine STATIC Source/Engine.cpp Source/KernelSse.cpp Source/KernelAvx.cpp Source/Sounds.cpp)
target_include_directories(pdengine PUBLIC Source)
if(MSVC)
    set_source_files_properties(Source/KernelAvx.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
    target_compile_definitions(pdengine PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
    target_compile_options(pdengine PRIVATE /fp:precise /O2 /utf-8)
endif()

target_sources(PocketDimension
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

target_compile_definitions(PocketDimension
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2=1
        # linked in, so that nothing depends on a loader DLL being on the machine
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        PD_BUILD_ID="${PD_BUILD_ID}")

target_link_libraries(PocketDimension
    PRIVATE
        PocketDimensionAssets
        pdengine
        bwfx
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_definitions(PocketDimension PUBLIC _USE_MATH_DEFINES)
    target_compile_options(PocketDimension PRIVATE /utf-8)
endif()

# The host harness: the REAL wrapper - parameters, MIDI, state, sounds on disk - with no DAW, no audio device, no window.
add_executable(pdhost test/hosttest.cpp)
target_link_libraries(pdhost PRIVATE PocketDimension pdengine)
target_include_directories(pdhost PRIVATE $<TARGET_PROPERTY:PocketDimension,INCLUDE_DIRECTORIES> "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(pdhost PRIVATE $<TARGET_PROPERTY:PocketDimension,COMPILE_DEFINITIONS>)
if(MSVC)
    target_compile_options(pdhost PRIVATE /utf-8)
endif()

# What the panel's test page is fed, from the engine itself.
add_executable(pdpanel test/paneldata.cpp)
target_link_libraries(pdpanel PRIVATE pdengine)
if(MSVC)
    target_compile_definitions(pdpanel PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
    target_compile_options(pdpanel PRIVATE /utf-8)
endif()
