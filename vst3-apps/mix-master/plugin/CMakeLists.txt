# MIX MASTER - the Mixalot Suite's master: LISTEN ALL over every Bus Strip
# in the session, the balance between them, the master chain (stage 3).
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
set(MM_BUILD_ID "261223.1")
project(MixMaster VERSION 1.0.0 LANGUAGES C CXX)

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
juce_add_plugin(MixMaster
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              MxMs
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Mix Master"
    PLUGIN_NAME              "Mix Master"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    # Smart App Control can block the freshly built vst3_helper.exe and fail
    # an otherwise good build at the manifest step. It is optional metadata.
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "Analyzer" "Mastering")

juce_add_plugin(MixalotMaster
    COMPANY_NAME             "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE              MxMa
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Mixalot Mix Master"
    PLUGIN_NAME              "Mixalot: Mix Master"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_AUTO_MANIFEST       FALSE
    VST3_CATEGORIES          "Fx" "Analyzer" "Mastering")

include("${CMAKE_CURRENT_SOURCE_DIR}/../../machine-art/machine-art.cmake")

function(mixmaster_setup TGT BRAND)

    juce_generate_juce_header(${TGT})

    # the meter and (later) the master chain run the Bus Strip engine
    set(BS_ENGINE "${CMAKE_CURRENT_SOURCE_DIR}/../../bus-strip/plugin/engine")
    set(BS_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../../bus-strip/plugin/src")

    # the drum family's shared machine-style parts (vst3-apps/machine-art)
    brokild_add_machine_art(${TGT})

    target_sources(${TGT} PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        engine/mm_balance.cpp
        ${BS_ENGINE}/bs_engine.cpp
        ${BS_ENGINE}/bs_params.cpp
        ${BS_ENGINE}/bs_buses.cpp
        ${BS_ENGINE}/bs_listen.cpp
        ${BS_SRC}/PluginProcessor.cpp
        ${BS_SRC}/PluginEditor.cpp)

    # MASTER mode compiles the real Bus Strip (its processor as a stand-in, its
    # panel). Its plug-in factory would collide with ours: renamed for this copy.
    set_source_files_properties ("${BS_SRC}/PluginProcessor.cpp" PROPERTIES
        COMPILE_DEFINITIONS "createPluginFilter=busStripCreatePluginFilterInMixMaster")
    # the Bus Strip's build id, read from its own CMakeLists so the two never disagree
    file (STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/../../bus-strip/plugin/CMakeLists.txt" BS_ID_LINE REGEX "^set[(]BS_BUILD_ID")
    string (REGEX MATCH "\"[0-9.]+\"" BS_BUILD_ID_Q "${BS_ID_LINE}")
    string (REPLACE "\"" "" BS_BUILD_ID "${BS_BUILD_ID_Q}")
    message (STATUS "Mix Master: compiling Bus Strip ${BS_BUILD_ID} for MASTER mode")

    target_include_directories(${TGT} PRIVATE "${BWFX_DIR}/adapter")

    target_compile_definitions(${TGT} PUBLIC
        MIXALOT_BRAND=${BRAND}
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        MM_BUILD_ID="${MM_BUILD_ID}"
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

mixmaster_setup(MixMaster 0)
mixmaster_setup(MixalotMaster 1)

# ---------------------------------------------------------------------------
# The host harness: the REAL wrapper (parameters, buses, latency, state,
# presets, LISTEN) with no DAW and no window.
add_executable(mmhost test/hosttest.cpp)
target_link_libraries(mmhost PRIVATE MixMaster)
target_include_directories(mmhost PRIVATE $<TARGET_PROPERTY:MixMaster,INCLUDE_DIRECTORIES>)
target_compile_definitions(mmhost PRIVATE $<TARGET_PROPERTY:MixMaster,COMPILE_DEFINITIONS>)

# The panel snapshot: renders the real editor to PNGs and measures it.
add_executable(mmshot test/shoteditor.cpp)
target_link_libraries(mmshot PRIVATE MixMaster)
target_include_directories(mmshot PRIVATE $<TARGET_PROPERTY:MixMaster,INCLUDE_DIRECTORIES>)
target_compile_definitions(mmshot PRIVATE $<TARGET_PROPERTY:MixMaster,COMPILE_DEFINITIONS>)

# The same snapshot on the Mixalot build (its title, its names): one harness,
# two products. Run it into its own folder.
add_executable(mmshotmx test/shoteditor.cpp)
target_link_libraries(mmshotmx PRIVATE MixalotMaster)
target_include_directories(mmshotmx PRIVATE $<TARGET_PROPERTY:MixalotMaster,INCLUDE_DIRECTORIES>)
target_compile_definitions(mmshotmx PRIVATE $<TARGET_PROPERTY:MixalotMaster,COMPILE_DEFINITIONS>)
