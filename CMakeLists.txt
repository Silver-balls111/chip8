cmake_minimum_required(VERSION 4.5)

project(chip8)

find_package(raylib CONFIG REQUIRED)

add_executable(chip8)

target_sources(chip8 PRIVATE main.cpp opcodes.cpp globals.cpp)

target_link_libraries(chip8 PRIVATE raylib)
