# DRUMEQ - the acoustic drum channel: one plug-in, a SOURCE per microphone,
# a shared KIT across every instance. VST3 + Standalone.
#
#   cmake -S . -B <build> -A x64 -DJUCE_DIR=<path to JUCE>
#   cmake --build <build> --config Release
#
# The engine bench in test/ is a separate, JUCE-free project; build and run it
# first whenever the engine changes.

cmake_minimum_required(VERSION 3.22)

# The build id goes on the face of the plugin. Bump it AND re-run
# cmake -S . -B <dir>, or it does not take.
set(DE_BUILD_ID "261218.1")
project(DrumEQ VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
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

# the shared house helpers (the patch folder) live with BWFX
if(NOT DEFINED BWFX_DIR)
    set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../BrokildWorldFX")
endif()

# Two products from ONE source (MIXALOT-DESIGN.md 12a): the first name - kept
# installed, projects use it - and the Mixalot name, a separate plug-in with
# its own code. The host shows PLUGIN_NAME; the file is PRODUCT_NAME (no ":"
# in a Windows file name). Everything else is the same function, so the two
# cannot drift apart.
juce_add_plugin(DrumEQ
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              DrEq
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "DrumEQ"
    PLUGIN_NAME              "DrumEQ"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    # Smart App Control can block the freshly built vst3_helper.exe and fail
    # an otherwise good build at the manifest step. It is optional metadata.
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "EQ" "Dynamics")

juce_add_plugin(MixalotDrum
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              MxDr
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Mixalot Drum"
    PLUGIN_NAME              "Mixalot: Drum"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "EQ" "Dynamics")

# The guitar family (DE_FAMILY 1, 261121.4): the same source, the guitar and
# bass SOURCE list (engine/de_sources_guitar.cpp), its own code, names, patch
# folder and shared block. Mixalot name only.
juce_add_plugin(MixalotGuitar
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              MxGt
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Mixalot Guitar"
    PLUGIN_NAME              "Mixalot: Guitar"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "EQ" "Dynamics")

include("${CMAKE_CURRENT_SOURCE_DIR}/../../machine-art/machine-art.cmake")

function(drumeq_setup TGT BRAND FAMILY)

    juce_generate_juce_header(${TGT})

    # the drum family's shared machine-style parts (vst3-apps/machine-art)
    brokild_add_machine_art(${TGT})

    target_sources(${TGT} PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        engine/de_engine.cpp
        engine/de_params.cpp
        engine/de_sources.cpp
        engine/de_sources_guitar.cpp
        engine/de_find.cpp)

    target_include_directories(${TGT} PRIVATE "${BWFX_DIR}/adapter")

    target_compile_definitions(${TGT} PUBLIC
        MIXALOT_BRAND=${BRAND}
        DE_FAMILY=${FAMILY}
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        DE_BUILD_ID="${DE_BUILD_ID}")

    target_link_libraries(${TGT}
        PRIVATE
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

    if(MSVC)
        target_compile_definitions(${TGT} PUBLIC _USE_MATH_DEFINES)
    endif()
endfunction()

drumeq_setup(DrumEQ 0 0)
drumeq_setup(MixalotDrum 1 0)
drumeq_setup(MixalotGuitar 1 1)

# ---------------------------------------------------------------------------
# The host harness: the REAL wrapper (parameters, buses, latency, state,
# presets, and the KIT between two instances) with no DAW and no window.
add_executable(dehost test/hosttest.cpp)
target_link_libraries(dehost PRIVATE DrumEQ)
target_include_directories(dehost PRIVATE $<TARGET_PROPERTY:DrumEQ,INCLUDE_DIRECTORIES>)
target_compile_definitions(dehost PRIVATE $<TARGET_PROPERTY:DrumEQ,COMPILE_DEFINITIONS>)

# The panel snapshot: renders the real editor to PNGs and measures it.
add_executable(deshot test/shoteditor.cpp)
target_link_libraries(deshot PRIVATE DrumEQ)
target_include_directories(deshot PRIVATE $<TARGET_PROPERTY:DrumEQ,INCLUDE_DIRECTORIES>)
target_compile_definitions(deshot PRIVATE $<TARGET_PROPERTY:DrumEQ,COMPILE_DEFINITIONS>)

# The guitar build's snapshot (the same harness, DE_FAMILY 1)
add_executable(gshot test/shoteditor.cpp)
target_link_libraries(gshot PRIVATE MixalotGuitar)
target_include_directories(gshot PRIVATE $<TARGET_PROPERTY:MixalotGuitar,INCLUDE_DIRECTORIES>)
target_compile_definitions(gshot PRIVATE $<TARGET_PROPERTY:MixalotGuitar,COMPILE_DEFINITIONS>)

# The guitar build's host harness: SHARE, LISTEN ALL on guitar tracks
add_executable(ghost test/guitarhost.cpp)
target_link_libraries(ghost PRIVATE MixalotGuitar)
target_include_directories(ghost PRIVATE $<TARGET_PROPERTY:MixalotGuitar,INCLUDE_DIRECTORIES>)
target_compile_definitions(ghost PRIVATE $<TARGET_PROPERTY:MixalotGuitar,COMPILE_DEFINITIONS>)

# The same snapshot on the Mixalot build (its title, its names): one harness,
# two products. Run it into its own folder.
add_executable(deshotmx test/shoteditor.cpp)
target_link_libraries(deshotmx PRIVATE MixalotDrum)
target_include_directories(deshotmx PRIVATE $<TARGET_PROPERTY:MixalotDrum,INCLUDE_DIRECTORIES>)
target_compile_definitions(deshotmx PRIVATE $<TARGET_PROPERTY:MixalotDrum,COMPILE_DEFINITIONS>)
