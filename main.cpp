#include "BoardGame_Framework.h"
#include <iostream>
#include<limits>
#include "MemoryUI.h"
#include "MemoryXOBoard.h"
#include "Numerical_Game.h"
#include "MisereGame5.h"
#include "DiamondGame.h"
#include "FiveByFive_Game.h"
#include "FourByFour_Game.h"
#include"FourInARow_Game.h"
#include"InfinityTicTacToe_Game.h"
#include"Pyramid_Game.h"
#include"SUS_Game.h"
#include "WordTicTacToe_Game.h"
using namespace std;

void play_memory_xo() {
    auto ui = std::make_shared<MemoryXOConsoleUI>();
    auto board = std::make_shared<MemoryXOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_misere() {
    auto ui = std::make_shared<misere_console_ui>();
    auto board = std::make_shared<misere_board>();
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
void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<diamond_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_FiveByFive() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_FourByFour() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_FourInARow() {
    auto ui = std::make_shared<FourInARowUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_Infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_SUS() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


void play_Word() {
    auto ui = std::make_shared<WordTicTacToeConsoleUI>();
    auto board = std::make_shared<WordTicTacToeBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


















int main() {
    while (true) {
        cout<< "FCAI Board Games Menu\n";
            cout<< "==============================\n";
            cout<< "1. Memory Tic-Tac-Toe(3x3)\n";
            cout<< "2. Numerical Tic-Tac-Toe(3x3 1 )\n";
            cout<<"3. Misere Tic-Tac-Toe\n";
        cout<<"4. SUS\n";
        cout<<"5. Word\n";
            cout<<"6. Diamond\n";
            cout<<"7. Five by five\n";
        cout<<"8. Four by four\n";
        cout<<"9. Four in a row\n";
        cout<<"10.Infinity\n";
        cout<<"11.Pyramid\n";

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
            case 3:
                play_misere();
                break;
            case 4:
                play_SUS();
                break;
            case 5:
                play_Word();
                break;
            case 6:
                play_diamond();
                break;
            case 7:
                play_FiveByFive();
                break;
            case 8:
                play_FourByFour();
                break;
            case 9:
                play_FourInARow();
                break;
            case 10:
                play_Infinity();
                break;
            case 11:
                play_pyramid();
                break;






        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}