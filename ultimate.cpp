#include "ultimate.h"

#include <algorithm>
#include <iostream>
#include <limits>
using namespace std;

ultimateBoard::ultimateBoard()
    : bgf::Board<int>(9, 9, BLANK) {

}
bool ultimateBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (next_small_board != -1) {
        int small_row = next_small_board / 3;
        int small_col = next_small_board % 3;
        if (x / 3 != small_row || y / 3 != small_col) {
            return false; // Move is not in the correct small board
        }
    }

    board[x][y] = sym;
    ++n_moves;

    // Update next_small_board based on the last move
    next_small_board = (x % 3) * 3 + (y % 3);

    return true;
}

bool ultimateBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;

    // Reset next_small_board to -1 (no restriction) after undo
    next_small_board = -1;

    return true;
}
int ultimateBoard::small_board_winner(int row, int col) const {
    int start_x = row * 3;
    int start_y = col * 3;

    // Check rows and columns
    for (int i = 0; i < 3; ++i) {
        if (board[start_x + i][start_y] != BLANK &&
            board[start_x + i][start_y] == board[start_x + i][start_y + 1] &&
            board[start_x + i][start_y] == board[start_x + i][start_y + 2]) {
            return board[start_x + i][start_y];
        }
        if (board[start_x][start_y + i] != BLANK &&
            board[start_x][start_y + i] == board[start_x + 1][start_y + i] &&
            board[start_x][start_y + i] == board[start_x + 2][start_y + i]) {
            return board[start_x][start_y + i];
        }
    }

    // Check diagonals
    if (board[start_x][start_y] != BLANK &&
        board[start_x][start_y] == board[start_x + 1][start_y + 1] &&
        board[start_x][start_y] == board[start_x + 2][start_y + 2]) {
        return board[start_x][start_y];
    }
    if (board[start_x][start_y + 2] != BLANK &&
        board[start_x][start_y + 2] == board[start_x + 1][start_y + 1] &&
        board[start_x][start_y + 2] == board[start_x + 2][start_y]) {
        return board[start_x][start_y + 2];
    }

    return BLANK; // No winner in this small board
}   
bool ultimateBoard::is_win(const bgf::Player<int>& player) const {
    int s = player.get_symbol();

    // Check each small board for a win
    for (int small_row = 0; small_row < 3; ++small_row) {
        for (int small_col = 0; small_col < 3; ++small_col) {
            if (small_board_winner(small_row, small_col) == s) {
                return true;
            }
        }
    }

    return false;
}

bool ultimateBoard::is_draw(const bgf::Player<int>& player) const {
    // The game is a draw if all small boards are filled and no player has won
    for (int small_row = 0; small_row < 3; ++small_row) {
        for (int small_col = 0; small_col < 3; ++small_col) {
            if (small_board_winner(small_row, small_col) == BLANK) {
                return false; // There's still an empty small board
            }
        }
    }
    return !is_win(player);
}

vector<bgf::Move<int>> ultimateBoard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;

    if (next_small_board != -1) {
        int small_row = next_small_board / 3;
        int small_col = next_small_board % 3;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                int x = small_row * 3 + i;
                int y = small_col * 3 + j;
                if (board[x][y] == BLANK) {
                    moves.emplace_back(x, y, symbol);
                }
            }
        }
    } else {
        for (int x = 0; x < rows; ++x) {
            for (int y = 0; y < columns; ++y) {
                if (board[x][y] == BLANK) {
                    moves.emplace_back(x, y, symbol);
                }
            }
        }
    }

    return moves;
}

ultimateConsoleUI::ultimateConsoleUI()
    : bgf::ConsoleUI<int>(9) {
}

array<shared_ptr<bgf::Player<int>>, 2> ultimateConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<int>>, 2> players;

    auto create_player = [this](const string& label, int symbol) -> shared_ptr<bgf::Player<int>> {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        if (type == PlayerType::HUMAN) {
            return make_shared<bgf::Player<int>>(name, symbol, type);
        } 
        return make_shared<bgf::RandomPlayer<int>>(name, symbol);
        
    };
}
optional<bgf::Move<int>> ultimateConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y;
    cout << "\n" << player.get_name() << " (symbol " << player.get_symbol()
        << "), enter x and y (0 to 8): ";

    while (!(cin >> x >> y) || x < 0 || x > 8 || y < 0 || y > 8) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter x and y (0 to 8): ";
    }

    return bgf::Move<int>(x, y, player.get_symbol());
}

