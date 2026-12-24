# MIXALOT: BUS - the Mixalot Suite's bus channel: EQ, compressor, transient
# shaper and saturation, set up by LISTEN.
# VST3 + Standalone.
#
#   cmake -S . -B <build> -A x64 -DJUCE_DIR=<path to JUCE>
#   cmake --build <build> --config Release
#
# The engine bench in test/ is a separate, JUCE-free project; build and run it
# first whenever the engine changes.

cmake_minimum_required(VERSION 3.22)

# The build id goes on the face of the plugin. Bump it AND re-run
# cmake -S . -B <dir>, or it does not take.
set(BS_BUILD_ID "261224.1")
project(BusStrip VERSION 1.0.0 LANGUAGES C CXX)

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

# The host shows PLUGIN_NAME; the file is PRODUCT_NAME (no ":" in a Windows
# file name).
juce_add_plugin(MixalotBus
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              MxBu
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Mixalot Bus"
    PLUGIN_NAME              "Mixalot: Bus"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    # Smart App Control can block the freshly built vst3_helper.exe and fail
    # an otherwise good build at the manifest step. It is optional metadata.
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "EQ" "Dynamics")

include("${CMAKE_CURRENT_SOURCE_DIR}/../../machine-art/machine-art.cmake")

function(busstrip_setup TGT)

    juce_generate_juce_header(${TGT})

    # the drum family's shared machine-style parts (vst3-apps/machine-art)
    brokild_add_machine_art(${TGT})

    target_sources(${TGT} PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        engine/bs_engine.cpp
        engine/bs_params.cpp
        engine/bs_buses.cpp
        engine/bs_listen.cpp)

    target_include_directories(${TGT} PRIVATE "${BWFX_DIR}/adapter")

    target_compile_definitions(${TGT} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        BS_BUILD_ID="${BS_BUILD_ID}")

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

busstrip_setup(MixalotBus)

# ---------------------------------------------------------------------------
# The host harness: the REAL wrapper (parameters, buses, latency, state,
# presets, LISTEN) with no DAW and no window.
add_executable(bshost test/hosttest.cpp ../../mix-master/plugin/engine/mm_balance.cpp)
target_link_libraries(bshost PRIVATE MixalotBus)
target_include_directories(bshost PRIVATE $<TARGET_PROPERTY:MixalotBus,INCLUDE_DIRECTORIES>)
target_compile_definitions(bshost PRIVATE $<TARGET_PROPERTY:MixalotBus,COMPILE_DEFINITIONS>)

# The panel snapshot: renders the real editor to PNGs and measures it.
add_executable(bsshot test/shoteditor.cpp)
target_link_libraries(bsshot PRIVATE MixalotBus)
target_include_directories(bsshot PRIVATE $<TARGET_PROPERTY:MixalotBus,INCLUDE_DIRECTORIES>)
target_compile_definitions(bsshot PRIVATE $<TARGET_PROPERTY:MixalotBus,COMPILE_DEFINITIONS>)
