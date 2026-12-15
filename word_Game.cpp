#include "word_Game.h"
#include <algorithm>
#include <fstream>
#include <unordered_set>
#include <string>
#include <iostream>
#include <limits>
#include <cctype>
#include <stdexcept>

// ==================== WordBoard ====================

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, BLANK)
{
    load_dictionary();
}

bool WordBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    sym = std::toupper(sym);

    if (!in_bounds(x, y) || board[x][y] != BLANK || sym < 'A' || sym > 'Z')
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

void WordBoard::load_dictionary()
{
    std::ifstream file("dic.txt");

    if (!file)
    {
        throw std::runtime_error("Could not open dic.txt");
    }

    std::string word;
    while (file >> word)
    {
        words.insert(word);
    }
};

bool WordBoard::is_win(const bgf::Player<char> &) const
{
    std::string w3{board[0][0], board[1][1], board[2][2]};
    std::string w4{board[0][2], board[1][1], board[2][0]};
    for (int i = 0; i < 3; i++)
    {
        std::string w{board[i][0], board[i][1], board[i][2]};
        std::string w2{board[0][i], board[1][i], board[2][i]};

        if (words.count(w) || words.count(w2) || words.count(w3) || words.count(w4))
        {
            return true;
        }
    }
    return false;
}

bool WordBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const
{
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve((9 - n_moves) * 26);

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                for (char c = 'A'; c <= 'Z'; c++)
                {
                    moves.emplace_back(i, j, c);
                }
            }
        }
    }
    return moves;
}

// ==================== WordMinimaxPlayer ====================

WordMinimaxPlayer::WordMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

int WordMinimaxPlayer::minimax(bgf::Board<char> &simulation, int depth,
                               bool myTurn, int alpha, int beta) const
{
    // WordBoard checks the letters on the board, regardless of player ID.
    // If it is my turn now, the opponent made the previous move.
    if (simulation.is_win(*this))
        return myTurn ? -10 - depth : 10 + depth;

    // A draw or an undecided position at the search limit scores zero.
    if (simulation.get_n_moves() == 9 || depth == 0)
        return 0;

    int best = myTurn ? -100 : 100;
    // Both players can play every letter, so they have the same legal moves.
    for (const auto &move : simulation.get_valid_moves(symbol))
    {
        if (!simulation.update_board(move))
            continue;

        int score = minimax(simulation, depth - 1, !myTurn, alpha, beta);
        simulation.undo_move(move);

        if (myTurn)
        {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        }
        else
        {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }

        // Further moves cannot improve the decision at the parent node.
        if (alpha >= beta)
            break;
    }
    return best;
}

std::optional<bgf::Move<char>> WordMinimaxPlayer::choose_move()
{
    if (!boardPtr || boardPtr->get_n_moves() >= 9 || boardPtr->is_win(*this))
        return std::nullopt;

    auto simulation = boardPtr->clone();
    if (!simulation)
        return std::nullopt;

    int best = -100;
    std::optional<bgf::Move<char>> choice;
    for (const auto &move : simulation->get_valid_moves(symbol))
    {
        if (!simulation->update_board(move))
            continue;

        // Three moves in total: my candidate, their reply, then my response.
        int score = minimax(*simulation, 2, false, best, 100);
        simulation->undo_move(move);

        if (score > best)
        {
            best = score;
            choice = move;
        }
    }
    return choice;
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players()
{
    auto create_player = [this](const std::string &label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<WordMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')};
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    char c;
    std::cout << "\n"
              << player.get_name() << " (" << player.get_symbol()
              << "), enter x and y (0 to 2) and a character: ";

    while (!(std::cin >> x >> y >> c) || x < 0 || x > 2 || y < 0 || y > 2 || !std::isalpha(static_cast<unsigned char>(c)))
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2 and a valid character: ";
    }

    return bgf::Move<char>(x, y, c);
}
