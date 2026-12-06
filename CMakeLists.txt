cmake_minimum_required(VERSION 4.1)
project(Game_assignment)

set(CMAKE_CXX_STANDARD 20)

add_executable(Game_assignment main.cpp
        "MemoryXOBoard.h"
        "MemoryXOBoard.cpp"
        "MemoryUI.cpp"
        "MemoryUI.h"
"Numerical_Game.cpp"
"Numerical_Game.h")
