#include "BoardGame_Framework.h"
#include "numrical.h"
#include <iostream>
#include "Obstacles_Game.h"
#include "Four_in_a_row.h"
#include "SUS.h"
#include <limits>
#include <memory>

    void play_numerical() {
    std::cout << "Starting Numerical XO Game...\n";
    auto ui = make_shared<NumericalUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}
void play_SUS() {
 std::cout << "Starting SUS Game...\n";
            auto ui = std::make_shared<SUSUI>();
            auto board = std::make_shared<SUSBoard>();
            auto players = ui->setup_players();

            bgf::GameEngine<char> game(board, players, ui);
            game.run();
}
void play_FourInARow() {
    std::cout << "Starting Four in a Row Game...\n";
    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Obstacles() {
    std::cout << "Starting Obstacle XO Game...\n";

    auto ui =std:: make_shared<ObstaclesConsoleUI>();
    auto board = std::make_shared<ObstaclesBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

}
   

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS game\n"
            << "2. Four in a Row\n"
            << "9. Numerical XO\n"
            << "10. Obstacle XO\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        if (choice == 1) {
            play_SUS();
        }
        else if (choice == 2) {
            play_FourInARow();
        }
        else
        if (choice == 9) {
            play_numerical();
        }
        else if (choice == 10) {
           play_Obstacles();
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
