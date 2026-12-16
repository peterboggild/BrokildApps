# ATOM offline bench - plain C++17, no JUCE.
#   cmake -S test -B <build> && cmake --build <build> --config Release
cmake_minimum_required(VERSION 3.22)
project(attest LANGUAGES CXX)
add_executable(attest bench.cpp ../engine/at_engine.cpp ../engine/at_presets.cpp)
target_compile_features(attest PRIVATE cxx_std_17)
if(MSVC)
    target_compile_definitions(attest PRIVATE _USE_MATH_DEFINES)
    target_compile_options(attest PRIVATE /O2 /W4 /fp:precise)
else()
    target_compile_options(attest PRIVATE -O2 -Wall -Wextra)
endif()

# the landing page demos
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/render.cpp")
    add_executable(atrender render.cpp ../engine/at_engine.cpp ../engine/at_presets.cpp
        ../../../kickstart/plugin/engine/ks_engine.cpp ../../../kickstart/plugin/engine/ks_presets.cpp
        ../../../snare-tactics/plugin/engine/st_engine.cpp ../../../snare-tactics/plugin/engine/st_presets.cpp
        ../../../hats-off/plugin/engine/ho_engine.cpp ../../../hats-off/plugin/engine/ho_presets.cpp)
    target_compile_features(atrender PRIVATE cxx_std_17)
    if(MSVC)
        target_compile_definitions(atrender PRIVATE _USE_MATH_DEFINES)
        target_compile_options(atrender PRIVATE /O2)
    endif()
endif()

# fit the engine to recorded toms (DRUMS-BUGLIST item 10)
add_executable(atfit fit.cpp ../engine/at_engine.cpp ../engine/at_presets.cpp)
target_compile_features(atfit PRIVATE cxx_std_17)
if(MSVC)
    target_compile_definitions(atfit PRIVATE _USE_MATH_DEFINES)
    target_compile_options(atfit PRIVATE /O2 /fp:precise)
endif()
