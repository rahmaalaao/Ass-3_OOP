#include "SUS.h"
#include <iostream>
#include <limits>
#include <algorithm>
// ==================== SUSBoard ====================


SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, ' ') {
}
int SUSBoard::count_sus(int x, int y) const
{
    auto check_line = [this](int x1, int y1, int x2, int y2, int x3, int y3)
    {
        return board[x1][y1] == 'S' && board[x2][y2] == 'U' && board[x3][y3] == 'S';
    };

    int count = 0;
    count += check_line(x, 0, x, 1, x, 2);                      // row
    count += check_line(0, y, 1, y, 2, y);                      // column
    if (x == y)     count += check_line(0, 0, 1, 1, 2, 2);      // main diagonal
    if (x + y == 2) count += check_line(0, 2, 1, 1, 2, 0);      // anti-diagonal
    return count;
}


bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }
    if (sym != 'S' && sym != 'U') {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    if (sym == 'S') {
        s_score += count_sus(x, y);
    } else if (sym == 'U') {
        u_score += count_sus(x, y);
    }
    return true;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9)     return false;
    return player.get_symbol() == 'S' ? s_score > u_score : u_score > s_score;
}
bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && s_score == u_score;
}
bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9)     return false;
    return player.get_symbol() == 'S' ? u_score > s_score : s_score > u_score;
}



vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == ' ') {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
SUSUI::SUSUI() : bgf::ConsoleUI<char>(3) {
}
array<shared_ptr<bgf::Player<char>>, 2> SUSUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN) {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }    
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };
    array<shared_ptr<bgf::Player<char>>, 2> players;
    players[0] = create_player("Player 1", 'S');
    players[1] = create_player("Player 2", 'U');
    return players;
}
optional<bgf::Move<char>> SUSUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << ") - Enter your move (row and column): ";
    while (!(std::cin >> x >> y) || !player.get_board_ptr()->in_bounds(x, y) || player.get_board_ptr()->get_cell(x, y) != ' ') {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid move. Please enter valid row and column: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
