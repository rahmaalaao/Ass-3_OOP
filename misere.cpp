#include "misere.h"
#include "BoardGame_Framework.h"
#include <iostream>
#include <algorithm>
// fekret el l3ba en bn3kes bdal ma el l3ab yb'a kasban b yb'a 5asran 

misereMinimaxPlayer::misereMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char misereMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}



MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, ' ') {
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    board[x][y] = move.get_symbol();
    n_moves++;

    return true;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    
    for (int i = 0; i < rows; ++i) {
        if (board[i][0] == symbol &&
            board[i][1] == symbol &&
            board[i][2] == symbol) {
            return true;
        }
    }

   
    for (int j = 0; j < columns; ++j) {
        if (board[0][j] == symbol &&
            board[1][j] == symbol &&
            board[2][j] == symbol) {
            return true;
        }
    }

    
    if (board[0][0] == symbol &&
        board[1][1] == symbol &&
        board[2][2] == symbol) {
        return true;
    }

    if (board[0][2] == symbol &&
        board[1][1] == symbol &&
        board[2][0] == symbol) {
        return true;
    }

    return false;
}

bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] == ' ') {
                return false;
            }
        }
    }

    return true;
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ') {
        return false;
    }

    board[x][y] = ' ';
    --n_moves;

    return true;
}


int misereMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth,
    bool is_maximizing
) const {

    if (sim_board.is_lose(*this)) {
        return -10 + depth;
    }

    if (sim_board.is_draw(*this)) {
        return 0;
    }

    char current_symbol = is_maximizing ? symbol : opponent_symbol();

    auto moves = sim_board.get_valid_moves(current_symbol);

    if (is_maximizing) {
        int best_score = -1000;

        for (const auto& move : moves) {
            sim_board.update_board(move);

            int score = minimax(sim_board, depth + 1, false);

            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
        }

        return best_score;
    }
    else {
        int best_score = 1000;

        for (const auto& move : moves) {
            sim_board.update_board(move);

            int score = minimax(sim_board, depth + 1, true);

            sim_board.undo_move(move);

            best_score = std::min(best_score, score);
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>> misereMinimaxPlayer::choose_move() {

    const bgf::Board<char>* original_board = get_board_ptr();

    if (!original_board) {
        return std::nullopt;
    }

    auto sim_board = original_board->clone();

    if (!sim_board) {
        return std::nullopt;
    }

    auto moves = sim_board->get_valid_moves(symbol);

    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -1000;

    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {

        sim_board->update_board(move);

        int score = minimax(*sim_board, 1, false);

        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}



MisereConsoleUI::MisereConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MisereConsoleUI::setup_players() {

    auto create_player = [this](
        const std::string& label,
        char symbol
    ) -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {

        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:
            return std::make_shared<misereMinimaxPlayer>(name, symbol);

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
MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {

    int x, y;

    std::cout << "\n" << player.get_name()
        << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) ||
        x < 0 || x > 2 ||
        y < 0 || y > 2) {

        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(),
            '\n'
        );

        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}