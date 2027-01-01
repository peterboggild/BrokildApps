cmake_minimum_required(VERSION 3.22)
project(AngstBench)

#  The engine is plain C++ and knows nothing about JUCE, so the bench builds
#  it directly: what the bench measures is exactly what the plug-in runs.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ENGINE ../Source/Engine.cpp ../Source/Presets.cpp)

function(an_tool name src)
    add_executable(${name} ${src} ${ENGINE})
    target_include_directories(${name} PRIVATE ../Source)
    if(MSVC)
        target_compile_definitions(${name} PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
        target_compile_options(${name} PRIVATE /fp:precise /O2)
        target_link_options(${name} PRIVATE /STACK:33554432)
    else()
        target_compile_options(${name} PRIVATE -O2 -fno-fast-math)
    endif()
endfunction()

an_tool(antest   bench.cpp)     # the gate: section 6 of ANGST-DESIGN.md
an_tool(anprobe  probe.cpp)     # prints and levels; asserts nothing
an_tool(anrender render.cpp)    # the demo phrases
an_tool(anpanel  paneldata.cpp) # the panel test page's data, from the engine
an_tool(anranges ranges.cpp)   # the faults and ranges of the check of 261231.4
an_tool(aninert  inert.cpp)    # which controls do nothing, in how many of the sounds
an_tool(anmutate mutate.cpp)   # MUTATE measured over all sounds
