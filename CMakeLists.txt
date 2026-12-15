cmake_minimum_required(VERSION 4.1)
project(Game_assignment)

set(CMAKE_CXX_STANDARD 20)

add_executable(Game_assignment main.cpp
        "MemoryXOBoard.h"
        "MemoryXOBoard.cpp"
        "MemoryUI.cpp"
        "MemoryUI.h"
"Numerical_Game.cpp"
"Numerical_Game.h"
        "MisereGame5.cpp"
        "MisereGame5.h"
        "DiamondGame.cpp"
        "DiamondGame.h"
        "FiveByFive_Game.cpp"
        "FiveByFive_Game.h"
        "FourByFour_Game.cpp"
        "FourByFour_Game.h"
        "FourInARow_Game.cpp"
        "FourInARow_Game.h"
        "InfinityTicTacToe_Game.cpp"
        "InfinityTicTacToe_Game.h"
        "Pyramid_Game.cpp"
        "Pyramid_Game.h"
        "SUS_Game.cpp"
        "SUS_Game.h"
        "WordTicTacToe_Game.cpp"
        "WordTicTacToe_Game.h"
)
