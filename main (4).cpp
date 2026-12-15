#include "BoardGame_Framework.h"
#include "numrical.h"
#include <iostream>
#include "Obstacles_Game.h"
#include <limits>
#include <memory>
#include "misere.h"
#include "Diamond.h"
#include "4x4_Game.h"
#include "SUS.h"
#include "Four_in_a_row.h"
#include "Pyramid_Game.h"
#include "5x5_tic_tac_toe.h"
#include "word_Game.h"
#include "ultimate.h"
#include <stdexcept>

void play_numerical()
{
    std::cout << "Starting Numerical XO Game...\n";
    auto ui = make_shared<NumericalUI>();
    auto board = make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}
void play_FourByFourGame()
{
    std::cout << "Starting 4×4_Game...\n";
    auto ui = make_shared<FourByFourConsoleUI>();
    auto board = make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Diamond()
{
    std::cout << "Starting Diamond XO Game...\n";

    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_Pyramid()
{
    std::cout << "Starting Pyramid Game...\n";

    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_SUS()
{
    std::cout << "Starting SUS Game...\n";

    auto ui = std::make_shared<SUSUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Obstacles()
{
    std::cout << "Starting Obstacle XO Game...\n";

    auto ui = std::make_shared<ObstaclesConsoleUI>();
    auto board = std::make_shared<ObstaclesBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Misere()
{
    std::cout << "Starting Misère XO Game...\n";

    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_Four_in_a_row()
{
    std::cout << "Starting Four in a row Game...\n";

    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_5x5_tic_tac_toe()
{
    std::cout << "Starting 5x5 tic tac toe Game...\n";

    auto ui = std::make_shared<FiveConsoleUI>();
    auto board = std::make_shared<FiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Word_Game()
{
    std::cout << "Starting Word Game...\n";

    try
    {
        auto ui = std::make_shared<WordConsoleUI>();
        auto board = std::make_shared<WordBoard>();
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }
    catch (const std::runtime_error &e)
    {
        std::cout << "Error:" << e.what() << '\n';
        return;
    }
}
void play_ultimate()
{
    std::cout << "Starting Ultimate Tic Tac Toe...\n";
    auto ui = std::make_shared<ultimateConsoleUI>();
    auto board = std::make_shared<ultimateBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

int main()
{
    while (true)
    {
        std::cout << "\n==============================\n"
                  << "   FCAI Board Games Menu\n"
                  << "==============================\n"
                  << "1. SUS\n"
                  << "2. Four_in_a_row\n"
                  << "3. 5x5_tic_tac_toe\n"
                  << "4. Word_Game\n"
                  << "5. Misère XO\n"
                  << "6. Diamond\n"
                  << "7. 4×4_Game\n"
                  << "8. Pyramid_Gambe\n"
                  << "9. Numerical XO\n"
                  << "10. Obstacle XO\n"
                  << "11. Ultimate XO\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 1)
        {
            play_SUS();
        }
        else if (choice == 2)
        {
            play_Four_in_a_row();
        }
        else if (choice == 3)
        {
            play_5x5_tic_tac_toe();
        }
        else if (choice == 4)
        {
            play_Word_Game();
        }
        else if (choice == 5)
        {
            play_Misere();
        }
        else if (choice == 6)
        {
            play_Diamond();
        }
        else if (choice == 7)
        {

            play_FourByFourGame();
        }
        else if (choice == 8)
        {

            play_Pyramid();
        }
        else if (choice == 9)
        {
            play_numerical();
        }
        else if (choice == 10)
        {
            play_Obstacles();
        }
        else if (choice == 11)
        {
            play_ultimate();
        }

        else if (choice == 0)
        {
            std::cout << "Exiting the program. Goodbye!\n";
            break;
        }
        else
        {
            std::cout << "Invalid choice. Try again.\n";
        }
    }
    return 0;
}