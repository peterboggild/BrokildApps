# RITE OF PASSAGE 2 offline bench: plain C++17, no JUCE. The effects are Rite of Passage's own, compiled from there.
#   cmake -S test -B <dir> ; cmake --build <dir> --config Release ; <dir>/Release/rite2test
cmake_minimum_required(VERSION 3.22)
project(rite2test LANGUAGES CXX)

set(ROP_ENGINE "${CMAKE_CURRENT_SOURCE_DIR}/../../../rite-of-passage/plugin/engine")
set(BWFX_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../../BrokildWorldFX" CACHE PATH "Brokild World FX")
add_subdirectory(${BWFX_DIR} bwfx)

add_executable(rite2test
    bench.cpp
    ../engine/rite2.cpp
    ${ROP_ENGINE}/rop_loudness.cpp
    ${ROP_ENGINE}/rop_effects.cpp
    ${ROP_ENGINE}/rop_effects_bwfx.cpp
    ${ROP_ENGINE}/rop_effects_more.cpp
    ${ROP_ENGINE}/rop_effects_third.cpp)
target_include_directories(rite2test PRIVATE ${ROP_ENGINE})
target_link_libraries(rite2test PRIVATE bwfx)
target_compile_features(rite2test PRIVATE cxx_std_17)
if(MSVC)
    target_compile_definitions(rite2test PRIVATE _USE_MATH_DEFINES)
    target_compile_options(rite2test PRIVATE /O2 /W3)
endif()
