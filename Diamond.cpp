#include "Diamond.h"
#include <iostream>
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <limits>

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, ' ') {
}

// el cells ely gowa el diamond bas
bool DiamondBoard::is_valid_cell(int x, int y) const {
    if (x < 0 || x >= 5 || y < 0 || y >= 5) {
        return false;
    // da gwa el board 
    }
    if (x == 0 || x == 4) {
        return y == 2;
    // 3ashan lma bnrsmha k diamond awel 5anten byt2floo
    }
    if (x == 1 || x == 3) {
        return y >= 1 && y <= 3;
    // 3ahan bnsheel awel 5ana bas
    }
    return true;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_valid_cell(x, y)) {
        return false;
        //bntaked en el makan feh el shoroot ely fo2
    }
    if (board[x][y] != ' ') {
        return false;
        // bntaked en el makan fady
    }

    board[x][y] = move.get_symbol();
    n_moves++;
    // zawd 7arka lw el shoroot tamam
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!is_valid_cell(x, y)) {
        return false;
    }
    if (board[x][y] == ' ') {
        return false;
    }

    board[x][y] = ' ';
    n_moves--;
    return true;
    // da 3aks el update_board 3ashan da byams7 lma el AI yfakar
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    //lw el direction ely hoa 3obara 3n 3dd el symbols ely howa 3ayzo y3mlhom win
    //lw el direction da -1  lsa mafeesh ay direction 3la el board
    //lw el direction da 0 3la el row
    //lw el direction da 1 3la el column
    //lw el direction da 2 3la el diagonal ely mn el top left lel bottom right
    //lw el direction da 3 3la el diagonal ely mn el top right lel bottom left
    bool three[4] = { false, false, false, false };
    bool four[4]  = { false, false, false, false };
    // el array dah 3ashan n5zen feh kol el a7temalat

    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {

             //ba3mel check 3la el row azzay eny amsek 5ana w ashof lw el 2 ely ba3daha fehom nafs el symbol
            if (j + 2 < 5 && board[i][j] == symbol && board[i][j+1] == symbol && board[i][j+2] == symbol) {
                three[0] = true;
            }
            //ba3mel check 3la el row azzay eny amsek 5ana w ashof lw el 3 ely ba3daha fehom nafs el symbol
            if (j + 3 < 5 && board[i][j] == symbol && board[i][j+1] == symbol && board[i][j+2] == symbol && board[i][j+3] == symbol) {
                four[0] = true;
            }

            //ba3mel check 3la el column azzay eny amsek 5ana w ashof lw el 2 ely ba3daha fehom nafs el symbol
            if (i + 2 < 5 && board[i][j] == symbol && board[i+1][j] == symbol && board[i+2][j] == symbol) {
                three[1] = true;
            }
            //ba3mel check 3la el column azzay eny amsek 5ana w ashof lw el 3 ely ba3daha fehom nafs el symbol
            if (i + 3 < 5 && board[i][j] == symbol && board[i+1][j] == symbol && board[i+2][j] == symbol && board[i+3][j] == symbol) {
                four[1] = true;
            }

            //ba3mel check 3la el diagonal ely mn el top left lel bottom right azzay eny amsek 5ana w ashof lw el 2 ely ba3daha fehom nafs el symbol
            if (i + 2 < 5 && j + 2 < 5 && board[i][j] == symbol && board[i+1][j+1] == symbol && board[i+2][j+2] == symbol) {
                three[2] = true;
            }
            // nafs el kalam bas bashof el 3 
            if (i + 3 < 5 && j + 3 < 5 && board[i][j] == symbol && board[i+1][j+1] == symbol && board[i+2][j+2] == symbol && board[i+3][j+3] == symbol) {
                four[2] = true;
            }

             //ba3mel check 3la el diagonal ely mnel top right lel bottom left eny amsek 5ana w ashof lw el 2 ely ba3daha fehom nafs el symbol
            if (i + 2 < 5 && j - 2 >= 0 && board[i][j] == symbol && board[i+1][j-1] == symbol && board[i+2][j-2] == symbol) {
                three[3] = true;
            }
            if (i + 3 < 5 && j - 3 >= 0 && board[i][j] == symbol && board[i+1][j-1] == symbol && board[i+2][j-2] == symbol && board[i+3][j-3] == symbol) {
                four[3] = true;
            }
        }
    }

    // lazem el 3 w el 4 ykono f directions mo5talfa
    for (int a = 0; a < 4; a++) {
        for (int b = 0; b < 4; b++) {
            if (a != b && three[a] && four[b]) {
                return true;
            }
        }
    }
    return false;
}

// draw = el board 5alas (mafeesh cell fadya) w mafeesh win
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (is_valid_cell(i, j) && board[i][j] == ' ') {
                return false;
            }
        }
    }
    return !is_win(player);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    //3amalna vector fady 3ashan a5zen feha kol el 7arakat el momkna 
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (is_valid_cell(i, j) && board[i][j] == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
    // da goz2 ll ai 3ashan by7tag ya3raf kol el 7arakat 2abl ma y5tar el a7san 
}

// el board el asly mabyt8ayar4, da bas lel 3ard: el cells el invalid btban '*'
std::vector<std::vector<char>> DiamondBoard::get_display_matrix() const {
    std::vector<std::vector<char>> display = board;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (!is_valid_cell(i, j)) {
                display[i][j] = '*';
            }
        }
    }
    // a3redly el board ba3d ma tsheel el goza ely msh hn7tagoo  w n7ot *
    return display;
}



diamondMinimaxPlayer::diamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char diamondMinimaxPlayer::opponent_symbol() const {
    if (symbol == 'X') {
        return 'O';
    }
    return 'X';
}

int diamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    // el ai bya3mel nos5a mn el board ygarab feha w depth 3dad el mostawyat ely hyfaker feha , is is_maximizing hwa el dor bta3na wla la
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI); // 3amalna obj lyna 
    bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::AI);// w wa7d ll 5sm

    if (sim_board.is_win(me)) {
        return 10 + depth;      // kol ma el win a2rab kol ma a7sn
    }
    if (sim_board.is_win(opp)) {
        return -10 - depth; // lw el 5sm kseb b3mel minus kda el maksab byb3d
    }

    char current = is_maximizing ? symbol : opponent_symbol(); // lw max yb2 ana ely l3bt dor el 5sm lw min eb2 el 3aks
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current);// bngib el 7arakat el mogoda 

    // draw aw wasalna lel depth el maximum
    if (moves.empty() || depth == 0) {
        return 0;
    }

    int best;
    if (is_maximizing) {
        best = -1000;
        for (const auto& m : moves) { // hgarab kol el 7arakat el mota7a 
            sim_board.update_board(m); // a7t el 3alama 3ala el makan ely garabtoo 
            best = std::max(best, minimax(sim_board, depth - 1, false)); // agarab kolo w a2aren a7san natiga
            sim_board.undo_move(m);// amsa7 el adeem 
        }
    }
    else {
        best = 1000;
        for (const auto& m : moves) {
            sim_board.update_board(m);
            best = std::min(best, minimax(sim_board, depth - 1, true));
            sim_board.undo_move(m);
        }
    }
    return best; // a5tar a2l tawa23 ll 5sm 
}

std::optional<bgf::Move<char>> diamondMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real_board = get_board_ptr();
    if (real_board == nullptr) {
        return std::nullopt; //bngeeb el board w netakeed anha mawgoda
    }

    std::unique_ptr<bgf::Board<char>> sim = real_board->clone(); // bn3mel simulation board ngarb 3aleeha 
    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(symbol);// bngeeb el 7arakat el mota7a 
    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = -1000; // a7san nateega wselt leha
    int best_index = 0;// a7san nateega makanha feen 

    for (int i = 0; i < (int)moves.size(); i++) { // ngarab kol 7araka
        sim->update_board(moves[i]); // nnfzha mo2ktan 
        int score = minimax(*sim, 4, false);   // ab3t el nos5a ll simulation board , w fakar l 4 mostwiat ly odam , b3daha el door ll monafes
        sim->undo_move(moves[i]);

        if (score > best_score) {
            best_score = score; // n2aren kol el mota7 w n5tar el a7san 
            best_index = i;
        }
    }
    return moves[best_index];
}



DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players; // n3mel la3been 
    char symbols[2] = { 'X', 'O' };
    std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; i++) {
        std::string name = prompt_player_name(labels[i]); // bns'l 3n el 'asm 
        bgf::PlayerType type = prompt_player_type(labels[i]);

        if (type == bgf::PlayerType::RANDOM) { //bn5tar type
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]); // computer random 
        }
        else if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<diamondMinimaxPlayer>(name, symbols[i]);//ai
        }
        else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);// human
        }
    }
    return players;
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y; // bta5od el value x ,o makanha feen 
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0-4): ";

    if (!(std::cin >> x >> y)) {
        if (std::cin.eof()) {
            std::exit(0);
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;   // el engine hay2ol Invalid move w yes2al tany
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}