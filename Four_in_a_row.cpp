#include "Four_in_a_row.h"
#include <iostream>
#include <limits>
#include <algorithm>
using namespace std;

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK)
{
}
bool FourInARowBoard::update_board(const bgf::Move<char> &move)
{
    int col = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(0, col) || (sym != 'X' && sym != 'O'))
    {
        return false;
    }

    int row = find_lowest_empty_row(col);
    if (row == -1)
    {
        return false;
    }

    board[row][col] = sym;
    ++n_moves;
    return true;
}
bool FourInARowBoard::is_win(const bgf::Player<char> &player) const
{
    const char sym = player.get_symbol();

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < columns; ++col)
        {
            if (board[row][col] != sym)
            {
                continue;
            }

            if (col + 3 < columns &&
                board[row][col + 1] == sym &&
                board[row][col + 2] == sym &&
                board[row][col + 3] == sym)
            {
                return true;
            }

            if (row + 3 < rows &&
                board[row + 1][col] == sym &&
                board[row + 2][col] == sym &&
                board[row + 3][col] == sym)
            {
                return true;
            }

            if (row + 3 < rows && col + 3 < columns &&
                board[row + 1][col + 1] == sym &&
                board[row + 2][col + 2] == sym &&
                board[row + 3][col + 3] == sym)
            {
                return true;
            }

            if (row + 3 < rows && col - 3 >= 0 &&
                board[row + 1][col - 1] == sym &&
                board[row + 2][col - 2] == sym &&
                board[row + 3][col - 3] == sym)
            {
                return true;
            }
        }
    }

    return false;
}
int FourInARowBoard::find_lowest_empty_row(int col) const
{
    for (int row = rows - 1; row >= 0; --row)
    {
        if (board[row][col] == BLANK)
        {
            return row;
        }
    }
    return -1; // Column is full
}
bool FourInARowBoard::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == rows * columns && !is_win(player);
}
FourInARowConsoleUI::FourInARowConsoleUI() : bgf::ConsoleUI<char>()
{
}
array<shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players()
{
    auto create_player = [this](const string &label, char symbol) -> shared_ptr<bgf::Player<char>>
    {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN)
        {
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        if (type == bgf::PlayerType::AI)
        {
            return make_shared<FourInARowMinimaxPlayer>(name, symbol);
        }
        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };
    array<shared_ptr<bgf::Player<char>>, 2> players;
    players[0] = create_player("Player 1", 'X');
    players[1] = create_player("Player 2", 'O');
    return players;
}
optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(
    const bgf::Player<char> &player)
{

    int col;
    const auto *board = player.get_board_ptr();

    while (true)
    {
        std::cout << "\n"
                  << player.get_name() << " ("
                  << player.get_symbol()
                  << ") - Enter a column (0-6): ";

        if (!(std::cin >> col))
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Please enter a number.\n";
            continue;
        }

        if (board && board->in_bounds(0, col) &&
            board->get_cell(0, col) == ' ')
        {
            return bgf::Move<char>(0, col, player.get_symbol());
        }

        std::cout << "Invalid column or that column is full. Try again.\n";
    }
}
vector<bgf::Move<char>>
FourInARowBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;

    for (int col = 0; col < columns; ++col)
    {
        if (board[0][col] == BLANK)
        {
            moves.emplace_back(0, col, symbol);
        }
    }

    return moves;
}
bool FourInARowBoard::undo_move(const bgf::Move<char> &move)
{
    int col = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(0, col))
    {
        return false;
    }

    // أول خانة مش فاضية من فوق هي آخر قطعة اتحطت في العمود
    for (int row = 0; row < rows; ++row)
    {
        if (board[row][col] != BLANK)
        {
            if (board[row][col] != symbol)
            {
                return false;
            }

            board[row][col] = BLANK;
            --n_moves;
            return true;
        }
    }

    return false; // العمود فاضي
}
unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const
{
    return std::make_unique<FourInARowBoard>(*this);
}
optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) {
        return nullopt;
    }

    // نبحث على نسخة حتى ما نغيّرش اللوحة الحقيقية.
    unique_ptr<bgf::Board<char>> sim_board = current_board->clone();
    if (!sim_board) {
        return nullopt;
    }

    vector<bgf::Move<char>> moves =
        sim_board->get_valid_moves(symbol);

    int best_score = numeric_limits<int>::lowest();
    optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        if (!sim_board->update_board(move)) {
            continue;
        }

        // بعد حركة الـAI، الدور التالي للخصم؛ لذلك false.
        int score = minimax(
            *sim_board,
            numeric_limits<int>::lowest(),
            numeric_limits<int>::max(),
            1,
            false
        );

        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}
char FourInARowMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourInARowMinimaxPlayer::evaluate_board(
    const bgf::Board<char>& sim_board) const {
    const int row_count = sim_board.get_rows();
    const int col_count = sim_board.get_columns();
    const char ai = symbol;
    const char opponent = opponent_symbol();
    int score = 0;

    // Score one group of four cells from the AI's point of view.
    auto evaluate_window = [&](int start_row, int start_col,
                               int row_step, int col_step) {
        int ai_count = 0;
        int opponent_count = 0;

        for (int i = 0; i < 4; ++i) {
            const char cell = sim_board.get_cell(
                start_row + i * row_step,
                start_col + i * col_step);

            if (cell == ai) {
                ++ai_count;
            } else if (cell == opponent) {
                ++opponent_count;
            }
        }

        if (ai_count == 4) {
            score += 100000;
        } else if (opponent_count == 4) {
            score -= 100000;
        } else if (ai_count == 3 && opponent_count == 0) {
            score += 100;
        } else if (opponent_count == 3 && ai_count == 0) {
            score -= 120;
        } else if (ai_count == 2 && opponent_count == 0) {
            score += 10;
        } else if (opponent_count == 2 && ai_count == 0) {
            score -= 10;
        }
    };

    // Start at every cell; the bounds checks keep each four-cell window on board.
    for (int row = 0; row < row_count; ++row) {
        for (int col = 0; col < col_count; ++col) {
            if (col + 3 < col_count) {
                evaluate_window(row, col, 0, 1); // Horizontal
            }
            if (row + 3 < row_count) {
                evaluate_window(row, col, 1, 0); // Vertical
            }
            if (row + 3 < row_count && col + 3 < col_count) {
                evaluate_window(row, col, 1, 1); // Down-right diagonal
            }
            if (row + 3 < row_count && col - 3 >= 0) {
                evaluate_window(row, col, 1, -1); // Down-left diagonal
            }
        }
    }

    return score;
}
int FourInARowMinimaxPlayer::minimax(bgf::Board<char> &sim_board, int alpha, int beta, int depth, bool is_maximizing) const {
    bgf::Player<char> ai_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(ai_probe)) return 100000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 100000;
    if (sim_board.is_draw(ai_probe) || depth >= MAX_DEPTH) return evaluate_board(sim_board);

    if (is_maximizing) {
        int max_eval = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            int eval = minimax(sim_board, alpha, beta, depth + 1, false);
            sim_board.undo_move(move);
            max_eval = std::max(max_eval, eval);
            alpha = std::max(alpha, eval);
            if (beta <= alpha) break; // Beta cut-off
        }
        return max_eval;
    } else {
        int min_eval = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            int eval = minimax(sim_board, alpha, beta, depth + 1, true);
            sim_board.undo_move(move);
            min_eval = std::min(min_eval, eval);
            beta = std::min(beta, eval);
            if (beta <= alpha) break; // Alpha cut-off
        }
        return min_eval;
    }
}