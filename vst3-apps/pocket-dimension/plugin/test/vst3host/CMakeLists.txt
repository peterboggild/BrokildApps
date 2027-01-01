#  A small VST3 host: the built .vst3 as a DAW meets it, MIDI learn through the host's own MIDI (vst3host.cpp).
#    cmake -S test/vst3host -B C:/Users/peter/b/_build/PocketDimension/vst3host -G "Visual Studio 18 2026" -A x64
#    cmake --build C:/Users/peter/b/_build/PocketDimension/vst3host --config Release
cmake_minimum_required(VERSION 3.22)
project(PocketDimensionVst3Host VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_DIR "C:/Users/peter/AudioDev/Projects/BrokildVSTTemplate/external/JUCE" CACHE PATH "JUCE checkout")
#  for the JUCE modules as well, so before they are added
add_compile_definitions(JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_VST=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 _CRT_SECURE_NO_WARNINGS)
add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
juce_add_console_app(pdvst3 PRODUCT_NAME "pdvst3")
target_sources(pdvst3 PRIVATE vst3host.cpp)
target_compile_definitions(pdvst3 PRIVATE JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(pdvst3 PRIVATE juce::juce_audio_processors juce::juce_audio_utils juce::juce_gui_extra juce::juce_recommended_config_flags)
