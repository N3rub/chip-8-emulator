cmake_minimum_required(VERSION 4.0)
project(chip8)

set(CMAKE_CXX_STANDARD 26)

add_executable(chip8 main.cpp
        src/C8.cpp
        src/C8.h)
