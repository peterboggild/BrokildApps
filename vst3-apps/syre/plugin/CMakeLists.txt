cmake_minimum_required(VERSION 3.22)

project(Syre VERSION 1.0.0)

# Build id: date (YYMMDD) plus that day's build number.
# Re-run cmake -S . -B <dir> after bumping or it does not take.
set(SY_BUILD_ID "270101.3")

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

# Brokild World FX - the shared rack, compiled in: Syre is an instrument.
if(NOT DEFINED BWFX_DIR)
    set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../BrokildWorldFX")
endif()
add_subdirectory("${BWFX_DIR}" bwfx)

juce_add_plugin(Syre
    COMPANY_NAME "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE Syre
    FORMATS VST3 Standalone
    PRODUCT_NAME "Syre"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    # Smart App Control on this machine blocks the freshly built, unsigned vst3_helper.exe, which fails an otherwise
    # good build at the manifest step after the DLL is already good. The file is optional.
    VST3_AUTO_MANIFEST FALSE
    VST3_CATEGORIES "Instrument" "Synth")

juce_generate_juce_header(Syre)

# Pictures that replace drawn parts of the panel (docs/PANEL-PARTS.md): <part name>.png in Source/ui/decals.
# A GLOB is read when CMake configures: run cmake -S . -B <dir> again after adding one.
file(GLOB SY_DECALS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Source/ui/decals/*.png")
list(LENGTH SY_DECALS SY_DECAL_COUNT)
message(STATUS "Syre: ${SY_DECAL_COUNT} decals")

juce_add_binary_data(SyreAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        Source/ui/ui.html
        Source/ui/da.js
        "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/panel-lang.js"
        "${BWFX_DIR}/ui/bwfx-rack.js"
        ${SY_DECALS})

target_sources(Syre
    PRIVATE
        Source/Engine.cpp
        Source/Sounds.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

target_compile_definitions(Syre
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2=1
        # linked in: a PC without the loader DLL on its PATH showed an error page instead of a panel
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        SY_BUILD_ID="${SY_BUILD_ID}")

target_link_libraries(Syre
    PRIVATE
        SyreAssets
        bwfx
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_definitions(Syre PUBLIC _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
endif()

# ---------------------------------------------------------------------------
# The host harness: the REAL wrapper - parameters, buses, MIDI, state - with no DAW, no audio device and no window.
add_executable(syhost test/hosttest.cpp)
target_link_libraries(syhost PRIVATE Syre)
target_include_directories(syhost PRIVATE $<TARGET_PROPERTY:Syre,INCLUDE_DIRECTORIES>)
target_include_directories(syhost PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(syhost PRIVATE $<TARGET_PROPERTY:Syre,COMPILE_DEFINITIONS>)

# Between versions: projects and sounds written by one version, opened by another (test/keeptest.cpp)
add_executable(sykeep test/keeptest.cpp)
target_link_libraries(sykeep PRIVATE Syre)
target_include_directories(sykeep PRIVATE $<TARGET_PROPERTY:Syre,INCLUDE_DIRECTORIES> "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(sykeep PRIVATE $<TARGET_PROPERTY:Syre,COMPILE_DEFINITIONS>)
if(MSVC)
    target_compile_options(sykeep PRIVATE /utf-8)
endif()
