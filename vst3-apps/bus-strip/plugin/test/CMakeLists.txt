# BUS STRIP offline bench - plain C++17, no JUCE.
#   cmake -S test -B <build> && cmake --build <build> --config Release
cmake_minimum_required(VERSION 3.22)
project(bstest LANGUAGES CXX)
set(BS_ENGINE ../engine/bs_engine.cpp ../engine/bs_params.cpp ../engine/bs_buses.cpp ../engine/bs_listen.cpp)
add_executable(bstest bench.cpp ${BS_ENGINE})
target_compile_features(bstest PRIVATE cxx_std_17)
if(MSVC)
    target_compile_definitions(bstest PRIVATE _USE_MATH_DEFINES)
    target_compile_options(bstest PRIVATE /O2 /W4 /fp:precise)
else()
    target_compile_options(bstest PRIVATE -O2 -Wall -Wextra)
endif()
