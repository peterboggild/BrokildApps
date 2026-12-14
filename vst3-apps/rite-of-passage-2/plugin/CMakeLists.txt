# RITE OF PASSAGE 2 — the simple transition processor, VST3 (owner, Tidespor input log entry 525).
#
#   cmake -S . -B <dir> -DR2_JUCE_DIR=<JUCE checkout>
#   cmake --build <dir> --config Release
#
# The effects are Rite of Passage's (../../rite-of-passage/plugin/engine), compiled from there: one engine, never a
# copy. The bench in test/ is JUCE-free and should be run first when the engine changes.

cmake_minimum_required(VERSION 3.22)
project(RITEOFPASSAGE2 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(R2_JUCE_DIR "" CACHE PATH "Path to an existing JUCE checkout")
if(R2_JUCE_DIR)
    add_subdirectory(${R2_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.13 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(ROP_ENGINE "${CMAKE_CURRENT_SOURCE_DIR}/../../rite-of-passage/plugin/engine")
set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../BrokildWorldFX" CACHE PATH "Brokild World FX")
add_subdirectory(${BWFX_DIR} bwfx)

juce_add_plugin(RITEOFPASSAGE2
    PLUGIN_MANUFACTURER_CODE  Brkd
    PLUGIN_CODE               Rop2
    COMPANY_NAME              "Brokild"
    BUNDLE_ID                 "dk.brokild.riteofpassage2"
    FORMATS                   VST3
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    VST3_AUTO_MANIFEST        FALSE
    VST3_CATEGORIES           Fx Modulation
    PRODUCT_NAME              "Rite of Passage 2")

juce_generate_juce_header(RITEOFPASSAGE2)

target_sources(RITEOFPASSAGE2 PRIVATE
    src/Processor.cpp
    src/Editor.cpp
    engine/rite2.cpp
    ${ROP_ENGINE}/rop_loudness.cpp
    ${ROP_ENGINE}/rop_effects.cpp
    ${ROP_ENGINE}/rop_effects_bwfx.cpp
    ${ROP_ENGINE}/rop_effects_more.cpp
    ${ROP_ENGINE}/rop_effects_third.cpp)
target_include_directories(RITEOFPASSAGE2 PRIVATE ${ROP_ENGINE})

# The build id: bump it for a new build AND re-run cmake -S . -B <dir>, or it will not take.
set(R2_BUILD_ID "261210.2")

target_compile_definitions(RITEOFPASSAGE2 PUBLIC
    R2_BUILD_ID="${R2_BUILD_ID}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(RITEOFPASSAGE2 PRIVATE
    bwfx
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

if(MSVC)
    target_compile_definitions(RITEOFPASSAGE2 PUBLIC _USE_MATH_DEFINES)
endif()

# The panel snapshot and the host test: the REAL processor and editor, with no DAW.
add_executable(rite2shot test/shot.cpp)
target_link_libraries(rite2shot PRIVATE RITEOFPASSAGE2)
target_include_directories(rite2shot PRIVATE $<TARGET_PROPERTY:RITEOFPASSAGE2,INCLUDE_DIRECTORIES>)
target_compile_definitions(rite2shot PRIVATE $<TARGET_PROPERTY:RITEOFPASSAGE2,COMPILE_DEFINITIONS>)

# The INSTALLED .vst3 in a real VST3 host: the loop crosses the VST3 boundary (test/vst3host.cpp).
juce_add_console_app(rite2vst3 PRODUCT_NAME "rite2vst3")
target_sources(rite2vst3 PRIVATE test/vst3host.cpp)
target_compile_definitions(rite2vst3 PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
target_link_libraries(rite2vst3 PRIVATE juce::juce_audio_processors juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
