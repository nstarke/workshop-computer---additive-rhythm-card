cmake_minimum_required(VERSION 3.13)
project(AdditiveRhythmTests CXX)
set(CMAKE_CXX_STANDARD 17)

# rhythm_engine.h is a header-only file one directory up.
# No Pico SDK, no ComputerCard — pure host build.
add_executable(test_rhythm test_rhythm.cpp)
target_include_directories(test_rhythm PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
