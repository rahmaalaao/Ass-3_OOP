
#include "Pyramid_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, INVALID) {

    board[0][2] = BLANK;

    for (int j = 1; j <= 3; ++j) {
        board[1][j] = BLANK;
    }

    for (int j = 0; j < 5; ++j) {
        board[2][j] = BLANK;
    }
}

bool PyramidBoard::is_playable(int x, int y) const {
    return in_bounds(x, y) && board[x][y] != INVALID;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!is_playable(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;

    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_playable(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    int winning_lines[7][6] = {
        {2, 0, 2, 1, 2, 2},
        {2, 1, 2, 2, 2, 3},
        {2, 2, 2, 3, 2, 4},
        {1, 1, 1, 2, 1, 3},
        {0, 2, 1, 2, 2, 2},
        {0, 2, 1, 1, 2, 0},
        {0, 2, 1, 3, 2, 4}
    };

    for (int i = 0; i < 7; ++i) {
        int x1 = winning_lines[i][0];
        int y1 = winning_lines[i][1];
        int x2 = winning_lines[i][2];
        int y2 = winning_lines[i][3];
        int x3 = winning_lines[i][4];
        int y3 = winning_lines[i][5];

        if (board[x1][y1] == symbol &&
            board[x2][y2] == symbol &&
            board[x3][y3] == symbol) {
            return true;
        }
    }

    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char>>
PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

// ==================== PyramidMinimaxPlayer ====================

PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int PyramidMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {

    bgf::Player<char> self_probe(
        this->name, this->symbol, bgf::PlayerType::AI
    );

    bgf::Player<char> opp_probe(
        "Opponent", opponent_symbol(), bgf::PlayerType::HUMAN
    );

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();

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

std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates =
        sim_board->get_valid_moves(this->symbol);

    if (candidates.empty()) return std::nullopt;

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

// ==================== PyramidConsoleUI ====================

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
PyramidConsoleUI::setup_players() {

    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:
            return std::make_shared<PyramidMinimaxPlayer>(name, symbol);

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
PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << "\n" << player.get_name()
        << " (" << player.get_symbol() << ")"
        << ", enter x and y (row 0-2, column 0-4): ";

    while (!(std::cin >> x >> y) ||
        x < 0 || x > 2 ||
        y < 0 || y > 4) {

        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::cout << "Invalid input. Enter row (0-2) and column (0-4): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
