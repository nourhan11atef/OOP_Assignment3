//
// Created by REC-3 on 12/5/2026.
//

#ifndef GAME_ASSIGNMENT_MEMORYUI_H
#define GAME_ASSIGNMENT_MEMORYUI_H



#include "BoardGame_Framework.h"
class MemoryXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    MemoryXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif //GAME_ASSIGNMENT_MEMORYUI_H