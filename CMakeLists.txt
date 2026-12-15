cmake_minimum_required(VERSION 3.16)
project(Game_assignment LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------------
# All game files (used by BOTH the console app and the GUI app)
# ---------------------------------------------------------------------------------
set(GAME_SOURCES
        BoardGame_Framework.h
        MemoryXOBoard.h            MemoryXOBoard.cpp
        MemoryUI.h                 MemoryUI.cpp
        Numerical_Game.h           Numerical_Game.cpp
        MisereGame5.h              MisereGame5.cpp
        DiamondGame.h              DiamondGame.cpp
        FiveByFive_Game.h          FiveByFive_Game.cpp
        FourByFour_Game.h          FourByFour_Game.cpp
        FourInARow_Game.h          FourInARow_Game.cpp
        InfinityTicTacToe_Game.h   InfinityTicTacToe_Game.cpp
        Pyramid_Game.h             Pyramid_Game.cpp
        SUS_Game.h                 SUS_Game.cpp
        WordTicTacToe_Game.h       WordTicTacToe_Game.cpp
)

# ---------------------------------------------------------------------------------
# 1) Console version  (main.cpp)
# ---------------------------------------------------------------------------------
add_executable(Game_assignment main.cpp ${GAME_SOURCES})

# ---------------------------------------------------------------------------------
# 2) GUI version (Qt)  (main_gui.cpp)  - Task 6 bonus
#    If CMake cannot find Qt, put the path of YOUR Qt kit here, e.g.:
#    set(CMAKE_PREFIX_PATH "C:/Qt/6.8.0/mingw_64")
# ---------------------------------------------------------------------------------
find_package(Qt6 QUIET COMPONENTS Widgets)
if (Qt6_FOUND)
    set(QT_WIDGETS Qt6::Widgets)
else ()
    find_package(Qt5 5.15 QUIET COMPONENTS Widgets)
    if (Qt5_FOUND)
        set(QT_WIDGETS Qt5::Widgets)
    endif ()
endif ()

if (QT_WIDGETS)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    add_executable(Game_GUI WIN32
            main_gui.cpp
            GuiTheme.h      GuiTheme.cpp
            GuiSession.h    GuiGames.cpp
            GuiWidgets.h    GuiWidgets.cpp
            GuiScreens.h    GuiScreens.cpp
            resources.qrc
            ${GAME_SOURCES}
    )
    target_link_libraries(Game_GUI PRIVATE ${QT_WIDGETS})

    # The Smart AI players search a lot of moves -> always optimise them, even in Debug
    if (NOT MSVC)
        target_compile_options(Game_GUI PRIVATE -O2)
    endif ()

    # Word Tic-Tac-Toe needs dic.txt next to the .exe
    add_custom_command(TARGET Game_GUI POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/dic.txt $<TARGET_FILE_DIR:Game_GUI>/dic.txt)

    # Windows: copy the Qt DLLs next to the .exe so it runs with a double-click
    if (WIN32)
        find_program(WINDEPLOYQT windeployqt
                HINTS "${Qt6_DIR}/../../../bin" "${Qt5_DIR}/../../../bin")
        if (WINDEPLOYQT)
            add_custom_command(TARGET Game_GUI POST_BUILD
                    COMMAND ${WINDEPLOYQT} --no-translations --no-system-d3d-compiler --no-opengl-sw
                    $<TARGET_FILE:Game_GUI>)
        endif ()
    endif ()
else ()
    message(STATUS "Qt was not found -> only the console game is built. "
            "Set CMAKE_PREFIX_PATH to your Qt folder to build Game_GUI.")
endif ()