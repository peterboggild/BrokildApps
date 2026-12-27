cmake_minimum_required(VERSION 3.22)

project(BlackRider VERSION 1.0.0)

# Build id: date (YYMMDD) plus the build number that day.
set(BK_BUILD_ID "261227.2")
set(BKL_BUILD_ID "261227.1")   # Black Rider Live, the second product below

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

# Brokild World FX — the shared global rack, compiled in (BWFX-DESIGN.md).
if(NOT DEFINED BWFX_DIR)
    set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../BrokildWorldFX")
endif()
add_subdirectory("${BWFX_DIR}" bwfx)

juce_add_plugin(BlackRider
    COMPANY_NAME "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE BlkR
    FORMATS VST3 Standalone
    PRODUCT_NAME "Black Rider"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    # Smart App Control on this machine blocks the freshly built, unsigned
    # vst3_helper.exe, so the manifest step fails an otherwise good build.
    # moduleinfo.json is optional metadata; hosts scan the binary without it.
    VST3_AUTO_MANIFEST FALSE
    VST3_CATEGORIES "Instrument" "Synth")

juce_generate_juce_header(BlackRider)

juce_add_binary_data(BlackRiderAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        Source/ui/ui.html
        "${BWFX_DIR}/ui/bwfx-rack.js")

target_sources(BlackRider
    PRIVATE
        Source/Engine.cpp
        Source/Seed.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

target_compile_definitions(BlackRider
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        BK_BUILD_ID="${BK_BUILD_ID}")

target_link_libraries(BlackRider
    PRIVATE
        BlackRiderAssets
        bwfx
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# BLACK RIDER LIVE - the same engine, patches and panel, plus the stage layer
# in Source/ui-live (locks, the small performance panel, the pad). Its own
# plug-in code, so both can sit in one project.
juce_add_plugin(BlackRiderLive
    COMPANY_NAME "Brokild"
    PLUGIN_MANUFACTURER_CODE Brkd
    PLUGIN_CODE BkRL
    FORMATS VST3 Standalone
    PRODUCT_NAME "Black Rider Live"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_AUTO_MANIFEST FALSE
    VST3_CATEGORIES "Instrument" "Synth")

juce_generate_juce_header(BlackRiderLive)

juce_add_binary_data(BlackRiderLiveAssets
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        Source/ui/ui.html
        Source/ui-live/live.js
        Source/ui-live/live.css
        "${BWFX_DIR}/ui/bwfx-rack.js")

target_sources(BlackRiderLive
    PRIVATE
        Source/Engine.cpp
        Source/Seed.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

target_compile_definitions(BlackRiderLive
    PUBLIC
        JUCE_WEB_BROWSER=1
        JUCE_USE_WIN_WEBVIEW2=1
        JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        BK_LIVE=1
        BK_BUILD_ID="${BKL_BUILD_ID}")

target_link_libraries(BlackRiderLive
    PRIVATE
        BlackRiderLiveAssets
        bwfx
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# The Live wrapper's gate: what a host is offered, the keyboard, the set, the state.
add_executable(brlivehost EXCLUDE_FROM_ALL test/live_host.cpp)
target_link_libraries(brlivehost PRIVATE BlackRiderLive)
target_include_directories(brlivehost PRIVATE $<TARGET_PROPERTY:BlackRiderLive,INCLUDE_DIRECTORIES> "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(brlivehost PRIVATE $<TARGET_PROPERTY:BlackRiderLive,COMPILE_DEFINITIONS>)

# The original's own gate, and old projects against a new build.
add_executable(brhost EXCLUDE_FROM_ALL test/host.cpp)
target_link_libraries(brhost PRIVATE BlackRider)
target_include_directories(brhost PRIVATE $<TARGET_PROPERTY:BlackRider,INCLUDE_DIRECTORIES> "${CMAKE_CURRENT_SOURCE_DIR}/Source")
target_compile_definitions(brhost PRIVATE $<TARGET_PROPERTY:BlackRider,COMPILE_DEFINITIONS>)
juce_add_console_app(bkold PRODUCT_NAME bkold)
juce_generate_juce_header(bkold)
target_sources(bkold PRIVATE test/old_projects.cpp)
target_compile_definitions(bkold PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(bkold PRIVATE juce::juce_audio_processors juce::juce_audio_utils juce::juce_recommended_config_flags)
set_target_properties(bkold PROPERTIES EXCLUDE_FROM_ALL TRUE)
