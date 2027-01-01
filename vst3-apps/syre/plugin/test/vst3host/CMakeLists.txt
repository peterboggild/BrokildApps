#  syvst3: a real VST3 host for one question - does a MIDI controller get THROUGH the VST3 format to Syre's own MIDI map?
#  (VST3 hands controllers to a plug-in as parameters, not as MIDI.)  It loads the built Syre.vst3 with JUCE's own hosting code.
#    cmake -S vst3-apps/syre/plugin/test/vst3host -B C:/Users/peter/b/_build/Syre/r2/vst3host -G "Visual Studio 18 2026" -A x64
#    cmake --build C:/Users/peter/b/_build/Syre/r2/vst3host --config Release
#    syvst3 [path to Syre.vst3] [break]
cmake_minimum_required(VERSION 3.22)
project(SyreVst3Host VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_DIR "C:/Users/peter/AudioDev/Projects/BrokildVSTTemplate/external/JUCE" CACHE PATH "JUCE checkout")
#  these must reach the JUCE modules themselves, so they are set before the modules are added
add_compile_definitions(JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_VST=0 JUCE_PLUGINHOST_AU=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
juce_add_console_app(syvst3 PRODUCT_NAME "syvst3")
target_sources(syvst3 PRIVATE host.cpp ../../Source/Engine.cpp)
target_include_directories(syvst3 PRIVATE ../../Source)
target_compile_definitions(syvst3 PRIVATE JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(syvst3 PRIVATE juce::juce_audio_processors juce::juce_audio_utils juce::juce_audio_devices juce::juce_gui_extra juce::juce_recommended_config_flags)
