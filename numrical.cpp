#include "numrical.h"
#include <iostream>
#include <limits>
#include <algorithm>
#include <utility>
using namespace std;

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {}
std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != 0 || num < 1 || num > 9) {
        return false;
    }
    if (used_numbers.count(num) > 0) {
        return false;
    }

    bool is_odd_turn = (n_moves % 2 == 0);
    if (is_odd_turn && num % 2 == 0) return false;
    if (!is_odd_turn && num % 2 != 0) return false;

    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& /*player*/) const {
    auto check_15 = [](int a, int b, int c) {
        return (a != 0 && b != 0 && c != 0) && (a + b + c == 15);
    };

    for (int i = 0; i < 3; ++i) {
        if (check_15(board[i][0], board[i][1], board[i][2])) return true;
        if (check_15(board[0][i], board[1][i], board[2][i])) return true;
    }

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

    int empty_cells = 0;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == 0) {
                ++empty_cells;
            }
        }
    }
    moves.reserve(empty_cells * 5);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == 0) {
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



NumericalMinimaxPlayer::NumericalMinimaxPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {}

int NumericalMinimaxPlayer::opponent_symbol() const {
    return (symbol % 2 == 1) ? 2 : 1;
}

int NumericalMinimaxPlayer::evaluate_board(
    const bgf::Board<int>& state, bool is_maximizing) const {
    const auto& cells = state.get_board_matrix();
    std::set<int> used;
    for (const auto& row : cells) {
        for (int value : row) {
            if (value != 0) used.insert(value);
        }
    }

    static constexpr int lines[8][6] = {
        {0,0,0,1,0,2}, {1,0,1,1,1,2}, {2,0,2,1,2,2},
        {0,0,1,0,2,0}, {0,1,1,1,2,1}, {0,2,1,2,2,2},
        {0,0,1,1,2,2}, {0,2,1,1,2,0}
    };

    const int next_symbol = is_maximizing ? symbol : opponent_symbol();
    int score = 0;

    // A line with one empty cell may be an immediate win for the player
    // who owns the required odd/even number.
    for (const auto& line : lines) {
        int sum = 0;
        int empty_count = 0;
        for (int k = 0; k < 3; ++k) {
            const int value = cells[line[k * 2]][line[k * 2 + 1]];
            if (value == 0) ++empty_count;
            else sum += value;
        }

        if (empty_count == 1) {
            const int needed = 15 - sum;
            if (needed >= 1 && needed <= 9 && used.count(needed) == 0) {
                const bool ai_owns_number = (needed % 2) == (symbol % 2);
                const bool can_play_now = (needed % 2) == (next_symbol % 2);
                if (ai_owns_number) score += can_play_now ? 2500 : 350;
                else score -= can_play_now ? 2500 : 350;
            }
        }
    }

    // The center 5 participates in four winning lines, so value controlling it.
    if (cells[1][1] == 5) {
        score += (symbol % 2 == 1) ? 30 : -30;
    } else if (cells[1][1] == 0 && used.count(5) == 0) {
        const bool odd_player_moves_now = (next_symbol % 2 == 1);
        if (odd_player_moves_now) {
            score += (symbol % 2 == 1)
                ? (is_maximizing ? 20 : -10)
                : (is_maximizing ? -20 : 10);
        }
    }

    return score;
}

int NumericalMinimaxPlayer::minimax(
    const bgf::Board<int>& board, int depth, int alpha, int beta,
    bool is_maximizing) const {
    const bgf::Player<int> me("AI", symbol, bgf::PlayerType::AI);
    const bgf::Player<int> opponent("Opponent", opponent_symbol(),
                                    bgf::PlayerType::HUMAN);

    if (board.is_win(me)) {
        // is_maximizing means the opponent just made the previous move.
        return is_maximizing ? -100000 - depth : 100000 + depth;
    }
    if (board.is_draw(me)) return 0;
    if (depth == 0) return evaluate_board(board, is_maximizing);

    const int current_symbol = is_maximizing ? symbol : opponent_symbol();
    const auto moves = board.get_valid_moves(current_symbol);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best = std::numeric_limits<int>::lowest();
        for (const auto& move : moves) {
            auto child = board.clone();
            if (!child || !child->update_board(move)) continue;
            best = std::max(best,
                minimax(*child, depth - 1, alpha, beta, false));
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    }

    int best = std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        auto child = board.clone();
        if (!child || !child->update_board(move)) continue;
        best = std::min(best,
            minimax(*child, depth - 1, alpha, beta, true));
        beta = std::min(beta, best);
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<int>> NumericalMinimaxPlayer::choose_move() {
    const auto* real_board = get_board_ptr();
    if (!real_board) return std::nullopt;

    const auto moves = real_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::lowest();
    std::optional<bgf::Move<int>> best_move;
    for (const auto& move : moves) {
        auto child = real_board->clone();
        if (!child || !child->update_board(move)) continue;

        const int score = minimax(*child, SEARCH_DEPTH,
            std::numeric_limits<int>::lowest(),
            std::numeric_limits<int>::max(), false);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}
NumericalUI::NumericalUI() : bgf::ConsoleUI<int>(3) {}

array<shared_ptr<bgf::Player<int>>, 2> NumericalUI::setup_players() {
    auto create_player = [this](const std::string& label, int symbol)
        -> std::shared_ptr<bgf::Player<int>> {
        const std::string name = prompt_player_name(label);
        const bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            return std::make_shared<bgf::Player<int>>(
                name, symbol, bgf::PlayerType::HUMAN);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<NumericalMinimaxPlayer>(name, symbol);
        }
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);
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