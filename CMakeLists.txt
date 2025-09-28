cmake_minimum_required(VERSION 4.0)
project(chip8)

set(CMAKE_CXX_STANDARD 26)

find_package(SDL2 REQUIRED)

add_executable(chip8 main.cpp
        src/C8.cpp
        src/C8.h
        src/Platform.cpp
        src/Platform.h)

target_link_libraries(chip8 SDL2::SDL2main SDL2::SDL2)