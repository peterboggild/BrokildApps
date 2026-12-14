# ORGAN DONOR / PIPES - the bench and the demo renderer of the pipe organ engine (no JUCE).
#   cmake -S . -B C:/Users/peter/b/_build/OrganDonor/pipes -G "Visual Studio 18 2026" -A x64
#   cmake --build C:/Users/peter/b/_build/OrganDonor/pipes --config Release
#   odpipestest [--quick]        odpipesrender <folder for the WAVs>
cmake_minimum_required(VERSION 3.20)
project(OrganDonorPipes CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(OD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../../Source)

add_library(odpipes STATIC ${OD_SRC}/od_pipes.cpp ${OD_SRC}/od_pipes.h ${OD_SRC}/od_common.h)
target_include_directories(odpipes PUBLIC ${OD_SRC})
if(MSVC)
    target_compile_options(odpipes PRIVATE /W4)
    target_compile_definitions(odpipes PUBLIC _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

add_executable(odpipestest bench_pipes.cpp pipes_testkit.h)
target_link_libraries(odpipestest PRIVATE odpipes)

add_executable(odpipesrender render_pipes.cpp pipes_testkit.h)
target_link_libraries(odpipesrender PRIVATE odpipes)
