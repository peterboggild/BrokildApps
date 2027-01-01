


cmake_minimum_required(VERSION 3.22)
project(AngstAuditHost VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_DIR "C:/Users/peter/AudioDev/Projects/BrokildVSTTemplate/external/JUCE" CACHE PATH "JUCE checkout")

add_compile_definitions(JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_VST=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 _CRT_SECURE_NO_WARNINGS)
add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
juce_add_console_app(auhost PRODUCT_NAME "auhost")
target_sources(auhost PRIVATE host.cpp)
target_compile_definitions(auhost PRIVATE JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(auhost PRIVATE juce::juce_audio_processors juce::juce_audio_utils juce::juce_gui_extra juce::juce_recommended_config_flags)
