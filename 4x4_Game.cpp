
#include "4×4_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdlib>
#include <utility>

// ==================== FourByFourBoard ====================

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {

    board[0][0] = 'O';
    board[0][2] = 'O';
    board[3][1] = 'O';
    board[3][3] = 'O';

    board[0][1] = 'X';
    board[0][3] = 'X';
    board[3][0] = 'X';
    board[3][2] = 'X';
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {

    int to_x = move.get_x();
    int to_y = move.get_y();
    char symbol = move.get_symbol();

    if (!move.has_origin()) {
        return false;
    }

    auto origin = move.get_origin();

    int from_x = origin->first;
    int from_y = origin->second;

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }

    if (board[from_x][from_y] != symbol) {
        return false;
    }

    if (board[to_x][to_y] != BLANK) {
        return false;
    }

    int dx = std::abs(to_x - from_x);
    int dy = std::abs(to_y - from_y);

    if (dx + dy != 1) {
        return false;
    }

    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = symbol;

    ++n_moves;

    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {

    if (!move.has_origin()) {
        return false;
    }

    auto origin = move.get_origin();

    int from_x = origin->first;
    int from_y = origin->second;

    int to_x = move.get_x();
    int to_y = move.get_y();

    char symbol = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }

    if (board[to_x][to_y] != symbol) {
        return false;
    }

    if (board[from_x][from_y] != BLANK) {
        return false;
    }

    board[to_x][to_y] = BLANK;
    board[from_x][from_y] = symbol;

    --n_moves;

    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {

    char symbol = player.get_symbol();

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 2; ++j) {

            if (board[i][j] == symbol &&
                board[i][j + 1] == symbol &&
                board[i][j + 2] == symbol) {

                return true;
            }
        }
    }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 4; ++j) {

            if (board[i][j] == symbol &&
                board[i + 1][j] == symbol &&
                board[i + 2][j] == symbol) {

                return true;
            }
        }
    }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {

            if (board[i][j] == symbol &&
                board[i + 1][j + 1] == symbol &&
                board[i + 2][j + 2] == symbol) {

                return true;
            }
        }
    }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {

            if (board[i][j + 2] == symbol &&
                board[i + 1][j + 1] == symbol &&
                board[i + 2][j] == symbol) {

                return true;
            }
        }
    }

    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {

    return false;
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {

    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>>
FourByFourBoard::get_valid_moves(char symbol) const {

    std::vector<bgf::Move<char>> moves;

    int dx[] = { -1, 1, 0, 0 };
    int dy[] = { 0, 0, -1, 1 };

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {

            if (board[i][j] == symbol) {

                for (int k = 0; k < 4; ++k) {

                    int nx = i + dx[k];
                    int ny = j + dy[k];

                    if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {

                        moves.emplace_back(nx, ny, symbol, i, j);
                    }
                }
            }
        }
    }

    return moves;
}

// ==================== FourByFourMinimaxPlayer ====================

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {

    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourByFourMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth,
    bool is_maximizing
) const {

    bgf::Player<char> self_probe(
        this->name, this->symbol, bgf::PlayerType::AI
    );

    bgf::Player<char> opp_probe(
        "Opponent", opponent_symbol(), bgf::PlayerType::HUMAN
    );

    if (sim_board.is_win(self_probe))
        return 10 - depth;

    if (sim_board.is_win(opp_probe))
        return depth - 10;

    if (depth == 4)
        return 0;

    if (is_maximizing) {

        int best_score = std::numeric_limits<int>::min();

        if (sim_board.get_valid_moves(this->symbol).empty())
            return 0;

        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {

            sim_board.update_board(move);

            best_score = std::max(
                best_score,
                minimax(sim_board, depth + 1, false)
            );

            sim_board.undo_move(move);
        }

        return best_score;
    }
    else {

        int best_score = std::numeric_limits<int>::max();

        if (sim_board.get_valid_moves(opponent_symbol()).empty())
            return 0;

        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {

            sim_board.update_board(move);

            best_score = std::min(
                best_score,
                minimax(sim_board, depth + 1, true)
            );

            sim_board.undo_move(move);
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {

    const bgf::Board<char>* board = this->get_board_ptr();

    if (!board)
        return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();

    if (!sim_board)
        return std::nullopt;

    std::vector<bgf::Move<char>> candidates =
        sim_board->get_valid_moves(this->symbol);

    if (candidates.empty())
        return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {

        sim_board->update_board(move);

        int score = minimax(*sim_board, 0, false);

        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FourByFourConsoleUI ====================

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
FourByFourConsoleUI::setup_players() {

    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {

        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:
            return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);

        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>>
FourByFourConsoleUI::get_human_move(
    const bgf::Player<char>& player) {

    int from_x, from_y;
    int to_x, to_y;

    std::cout << "\n" << player.get_name()
        << " (" << player.get_symbol() << ")"
        << ", enter from_x from_y to_x to_y (0 to 3): ";

    while (!(std::cin >> from_x >> from_y >> to_x >> to_y) ||
        from_x < 0 || from_x > 3 ||
        from_y < 0 || from_y > 3 ||
        to_x < 0 || to_x > 3 ||
        to_y < 0 || to_y > 3) {

        std::cin.clear();
        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::cout << "Invalid input. Enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(
        to_x, to_y, player.get_symbol(), from_x, from_y
    );
}
