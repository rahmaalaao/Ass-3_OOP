#include "5x5_tic_tac_toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FiveBoard ====================

FiveBoard::FiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool FiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int FiveBoard::count_sequences(char symbol) const
{
    int no_sequences = 0;
    for (int i = 0; i <= 2; ++i)
    {
        for (int j = 0; j <= 2; ++j)
        {
            if (board[i][j] == symbol && board[i + 1][j + 1] == symbol && board[i + 2][j + 2] == symbol)
                no_sequences++;
            if (board[i][j + 2] == symbol && board[i + 1][j + 1] == symbol && board[i + 2][j] == symbol)
                no_sequences++;
        }
        for (int j = 0; j <= 4; ++j)
        {
            if (board[j][i] == symbol && board[j][i + 1] == symbol && board[j][i + 2] == symbol)
                no_sequences++;
            if (board[i][j] == symbol && board[i + 1][j] == symbol && board[i + 2][j] == symbol)
                no_sequences++;
        }
    }
    return no_sequences;
}

bool FiveBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves == 24) {
        int x_score = count_sequences('X');
        int o_score = count_sequences('O');
        if (x_score > o_score && s == 'X') return true;
        else if (x_score < o_score && s == 'O') return true;
    }
    return false;
}

bool FiveBoard::is_lose(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    if (n_moves == 24) {
        int x_score = count_sequences('X');
        int o_score = count_sequences('O');
        if (x_score < o_score && s == 'X') return true;
        else if (x_score > o_score && s == 'O') return true;
    }
    return false;
}

bool FiveBoard::is_draw(const bgf::Player<char>&) const {
    int x_score = count_sequences('X');
    int o_score = count_sequences('O');
    return n_moves == 24 && x_score == o_score;
}

std::unique_ptr<bgf::Board<char>> FiveBoard::clone() const {
    return std::make_unique<FiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== FiveMinimaxPlayer ====================

FiveMinimaxPlayer::FiveMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Score completed triples and use open lines to estimate unfinished positions.
int FiveMinimaxPlayer::evaluate(const bgf::Board<char>& simulation) const {
    const auto& grid = simulation.get_board_matrix();
    bool finished = simulation.get_n_moves() == 24;
    const int directions[4][2] = {{0,1}, {1,0}, {1,1}, {1,-1}};
    const int weight[4] = {0, 1, 8, 100};
    int score = 0;
    for (int r = 0; r < 5; ++r) {
        for (int c = 0; c < 5; ++c) {
            for (const auto& d : directions) {
                int lastRow = r + 2 * d[0];
                int lastCol = c + 2 * d[1];
                if (lastRow < 0 || lastRow >= 5 || lastCol < 0 || lastCol >= 5)
                    continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char cell = grid[r + k*d[0]][c + k*d[1]];
                    if (cell == symbol) ++mine;
                    else if (cell != ' ') ++theirs;
                }
                // At move 24 only completed triples count.
                if (finished && mine < 3 && theirs < 3) continue;
                if (theirs == 0) score += weight[mine];
                if (mine == 0) score -= weight[theirs];
            }
        }
    }
    return score;
}

int FiveMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth,
                               bool myTurn, int alpha, int beta) const {
    if (sim_board.get_n_moves() >= 24 || depth == 0)
        return evaluate(sim_board);

    char opponent = (symbol == 'X') ? 'O' : 'X';
    int best = myTurn ? -INF : INF;
    for (const auto& move : sim_board.get_valid_moves(myTurn ? symbol : opponent)) {
        if (!sim_board.update_board(move)) continue;
        int value = minimax(sim_board, depth - 1, !myTurn, alpha, beta);
        sim_board.undo_move(move);

        if (myTurn) {
            best = std::max(best, value);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, value);
            beta = std::min(beta, best);
        }
        if (alpha >= beta) break;
    }
    return best;
}

std::optional<bgf::Move<char>> FiveMinimaxPlayer::choose_move() {
    if (!boardPtr || boardPtr->get_n_moves() >= 24) return std::nullopt;
    auto simulation = boardPtr->clone();
    if (!simulation) return std::nullopt;

    // Search three turns normally, then all remaining turns near the end.
    int remaining = 24 - simulation->get_n_moves();
    int depth = remaining <= 6 ? remaining : 3;
    int best = -INF;
    std::optional<bgf::Move<char>> choice;
    for (const auto& move : simulation->get_valid_moves(symbol)) {
        if (!simulation->update_board(move)) continue;
        int value = minimax(*simulation, depth - 1, false, best, INF);
        simulation->undo_move(move);
        if (value > best) {
            best = value;
            choice = move;
        }
    }
    return choice;
}

// ==================== FiveConsoleUI ====================

FiveConsoleUI::FiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FiveMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
