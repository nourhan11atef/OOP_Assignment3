#include "BoardGame_Framework.h"
#include <iostream>
#include<limits>
#include "MemoryUI.h"
#include "MemoryXOBoard.h"
#include "Numerical_Game.h"
using namespace std;

void play_memory_xo() {
    auto ui = std::make_shared<MemoryXOConsoleUI>();
    auto board = std::make_shared<MemoryXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        cout<< "FCAI Board Games Menu\n";
            cout<< "==============================\n";
            cout<< "1. Memory Tic-Tac-Toe(3x3)\n";
            cout<< "2. Numerical Tic-Tac-Toe(3x3 )\n";
            cout<< "0. Exit\n";
            cout<< "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_memory_xo();
            break;
            case 2:
                play_numerical();
             break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}