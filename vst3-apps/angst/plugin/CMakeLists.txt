cmake_minimum_required(VERSION 3.22)

project(Angst VERSION 1.0.0)

# Build id: date (YYMMDD) plus that day's build number.
# Re-run cmake -S . -B <dir> after bumping or it does not take.
set(AN_BUILD_ID "270101.5")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is not vendored. A local build passes -DJUCE_DIR=<your checkout>;
# a fresh clone or CI fetches it.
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

# Brokild World FX - the shared rack, compiled in. Angst is an
# instrument, so it carries the rack (the Martian Gain / Hairfryer rule
# cuts the other way for effects).
if(NOT DEFINED BWFX_DIR)
    set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../BrokildWorldFX")
endif()
add_subdirectory("${BWFX_DIR}" bwfx)

juce_add_plugin(Angst
    COMPANY_NAME "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE Angs
    FORMATS VST3 Standalone
    PRODUCT_NAME "Angst"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    # Smart App Control on this machine blocks the freshly built, unsigned
    # vst3_helper.exe, which fails an otherwise good build at the manifest
    # step after the DLL is already good. The file is optional.
    VST3_AUTO_MANIFEST FALSE
    # both written by tools/make-marks.js from the panel's own drawing
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/marks/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/marks/icon-small.png"
    VST3_CATEGORIES "Instrument" "Synth")

juce_generate_juce_header(Angst)

# Pictures that replace drawn parts of the panel (docs/PANEL-PARTS.md): <part name>.png in Source/ui/decals.
# A GLOB is read when CMake configures: run cmake -S . -B <dir> again after adding one.
file(GLOB AN_DECALS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/decals/*.png")
list(LENGTH AN_DECALS AN_DECAL_COUNT)
message(STATUS "Angst: ${AN_DECAL_COUNT} decals")

juce_add_binary_data(AngstAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        Source/ui/ui.html
        Source/ui/skins.js
        Source/ui/marks/name.png
        Source/ui/da.js
        "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/panel-lang.js"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/mutate.js"
        "${BWFX_DIR}/ui/bwfx-rack.js"
        ${AN_DECALS})

target_sources(Angst
    PRIVATE
        Source/Engine.cpp
        Source/Presets.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

target_compile_definitions(Angst
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2=1
        #  Every other WebView plug-in in the fleet loads WebView2Loader.dll
        #  dynamically and is found on this machine only because the Windows
        #  Performance Toolkit happens to be on PATH. Peter's work PC showed
        #  Internet Explorer's error page instead of a panel. Link it in.
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        AN_BUILD_ID="${AN_BUILD_ID}")

target_link_libraries(Angst
    PRIVATE
        AngstAssets
        bwfx
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_definitions(Angst PUBLIC _USE_MATH_DEFINES)
endif()

# ---------------------------------------------------------------------------
# The host harness: the REAL wrapper - parameters, buses, MIDI, state - with
# no DAW, no audio device and no window.
add_executable(anhost test/hosttest.cpp)
target_link_libraries(anhost PRIVATE Angst)
target_include_directories(anhost PRIVATE $<TARGET_PROPERTY:Angst,INCLUDE_DIRECTORIES>)
target_include_directories(anhost PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(anhost PRIVATE $<TARGET_PROPERTY:Angst,COMPILE_DEFINITIONS>)
