#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include <iostream>
#include "numrical.h"
#include <memory>
using namespace std;


void play_numerical() {
    auto ui = make_shared<NumericalUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "9. Numerical Tic-Tac-Toe (3x3)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        if (choice == 9) {
            play_numerical();
        }
        else if (choice == 1) {
            play_xo();
        }
        else if (choice == 0) {
            std::cout << "Exiting the program. Goodbye!\n";
            break;
        }
        else {
            std::cout << "Invalid choice. Try again.\n";
        }

    }
    return 0;
}