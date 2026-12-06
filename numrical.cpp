#include "numrical.h"
#include <iostream>
#include <limits>
using namespace std;

// ==================== NumericalBoard ====================

// Calls the parent Board constructor: 3 rows, 3 cols, filled with 0 (empty)
NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    // 1. Check bounds, empty cell, valid range (1-9), and not already used
    if (!in_bounds(x, y) || board[x][y] != 0 || num < 1 || num > 9) {
        return false;
    }
    if (used_numbers.count(num) > 0) {
        return false;
    }

    // 2. Check turn parity: Player 1 (even n_moves) = Odd, Player 2 (odd n_moves) = Even
    bool is_odd_turn = (n_moves % 2 == 0);
    if (is_odd_turn && num % 2 == 0) return false;
    if (!is_odd_turn && num % 2 != 0) return false;

    // 3. Place the number and record it
    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& /*player*/) const {
    // Helper lambda: true if all 3 cells are non-zero and sum to 15
    auto check_15 = [](int a, int b, int c) {
        return (a != 0 && b != 0 && c != 0) && (a + b + c == 15);
    };

    // Check all 3 rows and 3 columns
    for (int i = 0; i < 3; ++i) {
        if (check_15(board[i][0], board[i][1], board[i][2])) return true;
        if (check_15(board[0][i], board[1][i], board[2][i])) return true;
    }

    // Check both diagonals
    if (check_15(board[0][0], board[1][1], board[2][2])) return true;
    if (check_15(board[0][2], board[1][1], board[2][0])) return true;

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return (n_moves == 9 && !is_win(player));
}

vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;
    bool want_odd = (symbol % 2 != 0);

    // Estimate the maximum possible moves and reserve space to optimize allocations
    int empty_cells = 0;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == 0) {
                ++empty_cells;
            }
        }
    }
    // Each empty cell can have at most 5 possible numbers (odd or even)
    moves.reserve(empty_cells * 5);

    // Loop over every cell on the 3x3 board
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == 0) {
                // Try every unused odd (1,3,5,7,9) or even (2,4,6,8) number
                for (int num = (want_odd ? 1 : 2); num <= 9; num += 2) {
                    if (used_numbers.count(num) == 0) {
                        moves.emplace_back(i, j, num);
                    }
                }
            }
        }
    }
    return moves;
}

// ==================== NumericalUI ====================

NumericalUI::NumericalUI() : bgf::ConsoleUI<int>(3) {}

array<shared_ptr<bgf::Player<int>>, 2> NumericalUI::setup_players() {
    auto create_player = [this](const string& label, int symbol) -> shared_ptr<bgf::Player<int>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        // Uses the framework's built-in RandomPlayer for computer turns
        return make_shared<bgf::RandomPlayer<int>>(name, symbol);
    };

    return {
        create_player("Player 1 (Odd: 1,3,5,7,9)", 1),
        create_player("Player 2 (Even: 2,4,6,8)", 2)
    };
}

optional<bgf::Move<int>> NumericalUI::get_human_move(const bgf::Player<int>& player) {
    bool is_odd = (player.get_symbol() % 2 != 0);
    int x, y, num;

    cout << "\n" << player.get_name() << " (" << (is_odd ? "Odd" : "Even")
              << "), enter row (0-2), col (0-2), and number: ";

    if (!(cin >> x >> y >> num)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    return bgf::Move<int>(x, y, num);
}