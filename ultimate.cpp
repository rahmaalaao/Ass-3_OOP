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
       bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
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

ultimateMinimaxPlayer::ultimateMinimaxPlayer(string name, int symbol, int opp_symbol)
    : bgf::Player<int>(name, symbol, bgf::PlayerType::AI), opp_symbol(opp_symbol) {
}

// hena bnst5dem clone le kol 7araka badal update w undo
// 3ashan undo_move bta3 el board bt3mel next_small_board = -1 w da by5arab el simulation
int ultimateMinimaxPlayer::minimax(const bgf::Board<int>& board, int depth,
                                   int alpha, int beta, bool is_maximizing) const {
    bgf::Player<int> me("me", symbol, bgf::PlayerType::AI);         // 3amalna obj lyna
    bgf::Player<int> opp("opp", opp_symbol, bgf::PlayerType::AI);   // w wa7d ll 5sm

    if (board.is_win(me)) {
        return 100 + depth;     // kol ma el win a2rab (depth akbar) kol ma a7san
    }
    if (board.is_win(opp)) {
        return -100 - depth;    // lw el 5sm kseb b3mel minus, w el 5asara el ab3a a7san
    }

    int current = is_maximizing ? symbol : opp_symbol; // lw max yb2a ana ely bel3ab, lw min yb2a el 5sm
    vector<bgf::Move<int>> moves = board.get_valid_moves(current); // bngeeb kol el 7arakat el mota7a

    // draw aw wasalna lel depth el maximum
    if (moves.empty() || depth == 0) {
        return 0;
    }

    if (is_maximizing) {
        int best = -1000;
        for (const auto& m : moves) {                       // hgarab kol el 7arakat el mota7a
            unique_ptr<bgf::Board<int>> child = board.clone(); // bncopy el board 3ashan mn5arabsh el asly
            child->update_board(m);                         // bnnafz el 7araka 3ala el nos5a bas
            best = max(best, minimax(*child, depth - 1, alpha, beta, false)); // a2aren a7san natiga
            alpha = max(alpha, best);                       // bn7aded a7san 7aga el max 3arfha l7ad dlw2ty
            if (beta <= alpha) {
                break;                                      // pruning: el 5sm msh hyseeb el far3 da, f mafeesh fayda nkamel
            }
        }
        return best;
    }
    else {
        int best = 1000;
        for (const auto& m : moves) {
            unique_ptr<bgf::Board<int>> child = board.clone();
            child->update_board(m);
            best = min(best, minimax(*child, depth - 1, alpha, beta, true)); // el 5sm byakhtar a2al natiga lena
            beta = min(beta, best);
            if (beta <= alpha) {
                break;                                      // pruning: ehna msh hnakhtar el far3 da
            }
        }
        return best;
    }
}

optional<bgf::Move<int>> ultimateMinimaxPlayer::choose_move() {
    const bgf::Board<int>* real_board = get_board_ptr();
    if (real_board == nullptr) {
        return nullopt; // bngeeb el board w netakeed enha mawgoda
    }

    vector<bgf::Move<int>> moves = real_board->get_valid_moves(symbol); // el 7arakat el mota7a ely a2dar a3melha
    if (moves.empty()) {
        return nullopt;
    }

    int best_score = -1000; // a7san nateega wselt leha
    int best_index = 0;     // a7san nateega makanha feen

    for (int i = 0; i < (int)moves.size(); i++) {               // ngarab kol 7araka
        unique_ptr<bgf::Board<int>> child = real_board->clone(); // nos5a lel simulation
        child->update_board(moves[i]);                          // nnafzha 3ala el nos5a
        int score = minimax(*child, 3, -1000, 1000, false);     // bnfakar 3 mostawyat odam, w b3daha dor el monafes
                                                                // 3 bas 3ashan el board 81 5ana w mayb2ash be6e2

        if (score > best_score) {                               // n2aren kol el mota7 w n5tar el a7san
            best_score = score;
            best_index = i;
        }
    }
    return moves[best_index];
}
array<shared_ptr<bgf::Player<int>>, 2> ultimateConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<int>>, 2> players; // n3mel la3been
    int symbols[2] = { 1, 2 };                      // el symbols lazem tkon mo5talfa 3an BLANK
    string labels[2] = { "Player 1", "Player 2" };

    for (int i = 0; i < 2; i++) {
        string name = prompt_player_name(labels[i]);         // bns2al 3n el asm
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) {               // bn5tar type
            players[i] = make_shared<bgf::RandomPlayer<int>>(name, symbols[i]); // computer random
        }
        else if (type == bgf::PlayerType::AI) {
            players[i] = make_shared<ultimateMinimaxPlayer>(name, symbols[i], symbols[1 - i]); // ai, w bnb3tlo symbol el 5sm
        }
        else {
            players[i] = make_shared<bgf::Player<int>>(name, symbols[i], bgf::PlayerType::HUMAN); // human
        }
    }
    return players; // el function el adema kant mabtrg3sh 7aga
}