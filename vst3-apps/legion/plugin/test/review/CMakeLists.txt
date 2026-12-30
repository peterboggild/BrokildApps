# LEGION review probes (2026-12-30) - plain C++17, no JUCE.
#   cmake -S test/review -B C:/Users/peter/b/_build/Legion/review -G "Visual Studio 18 2026" -A x64
#   cmake --build C:/Users/peter/b/_build/Legion/review --config Release
cmake_minimum_required(VERSION 3.22)
project(legionreview LANGUAGES CXX)

set(ENGINE
    ../../engine/legion_fft.cpp
    ../../engine/legion_analysis.cpp
    ../../engine/legion_shifter.cpp
    ../../engine/legion_harmonizer.cpp
    ../../engine/legion_leveller.cpp)

function(review_target name)
    add_executable(${name} ${ARGN})
    target_compile_features(${name} PRIVATE cxx_std_17)
    if(MSVC)
        target_compile_definitions(${name} PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
        target_compile_options(${name} PRIVATE /O2 /W3 /fp:precise)
    else()
        target_compile_options(${name} PRIVATE -O2 -Wall)
    endif()
endfunction()

review_target(legionreview probe_ship.cpp ${ENGINE})

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/probe_proto.cpp)
    file(GLOB PROTO proto/*.cpp)
    review_target(legionproto probe_proto.cpp render.cpp ${PROTO} ${ENGINE})
endif()

# BEFORE / AFTER on real takes
review_target(legionvocals vocals.cpp ${PROTO} ${ENGINE})
