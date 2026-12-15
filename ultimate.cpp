#include "ultimate.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>

ultimateBoard::ultimateBoard() : bgf::Board<int>(9, 9, 0) {}

int ultimateBoard::small_board_winner(int small_row, int small_col) const {
    const int start_row = small_row * 3;
    const int start_col = small_col * 3;

    for (int i = 0; i < 3; ++i) {
        if (board[start_row + i][start_col] != BLANK &&
            board[start_row + i][start_col] == board[start_row + i][start_col + 1] &&
            board[start_row + i][start_col] == board[start_row + i][start_col + 2]) {
            return board[start_row + i][start_col];
        }
        if (board[start_row][start_col + i] != BLANK &&
            board[start_row][start_col + i] == board[start_row + 1][start_col + i] &&
            board[start_row][start_col + i] == board[start_row + 2][start_col + i]) {
            return board[start_row][start_col + i];
        }
    }

    if (board[start_row][start_col] != BLANK &&
        board[start_row][start_col] == board[start_row + 1][start_col + 1] &&
        board[start_row][start_col] == board[start_row + 2][start_col + 2]) {
        return board[start_row][start_col];
    }
    if (board[start_row][start_col + 2] != BLANK &&
        board[start_row][start_col + 2] == board[start_row + 1][start_col + 1] &&
        board[start_row][start_col + 2] == board[start_row + 2][start_col]) {
        return board[start_row][start_col + 2];
    }

    return BLANK;
}

bool ultimateBoard::is_small_board_full(int small_row, int small_col) const {
    const int start_row = small_row * 3;
    const int start_col = small_col * 3;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (board[start_row + r][start_col + c] == BLANK) {
                return false;
            }
        }
    }
    return true;
}

bool ultimateBoard::update_board(const bgf::Move<int>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const int symbol = move.get_symbol();

    if (!in_bounds(row, col) || board[row][col] != BLANK ||
        (symbol != 1 && symbol != 2)) {
        return false;
    }

    const int current_board_row = row / 3;
    const int current_board_col = col / 3;
    if (small_board_winner(current_board_row, current_board_col) != BLANK ||
        is_small_board_full(current_board_row, current_board_col)) {
        return false;
    }

    if (next_small_board != -1) {
        const int required_row = next_small_board / 3;
        const int required_col = next_small_board % 3;
        const bool required_board_closed =
            small_board_winner(required_row, required_col) != BLANK ||
            is_small_board_full(required_row, required_col);

        if (!required_board_closed &&
            (current_board_row != required_row || current_board_col != required_col)) {
            return false;
        }
    }

    board[row][col] = symbol;
    ++n_moves;

    const int target = (row % 3) * 3 + (col % 3);
    const int target_row = target / 3;
    const int target_col = target % 3;
    if (small_board_winner(target_row, target_col) != BLANK ||
        is_small_board_full(target_row, target_col)) {
        next_small_board = -1;
    } else {
        next_small_board = target;
    }

    return true;
}

bool ultimateBoard::is_win(const bgf::Player<int>& player) const {
    const int symbol = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if (small_board_winner(i, 0) == symbol &&
            small_board_winner(i, 1) == symbol &&
            small_board_winner(i, 2) == symbol) return true;
        if (small_board_winner(0, i) == symbol &&
            small_board_winner(1, i) == symbol &&
            small_board_winner(2, i) == symbol) return true;
    }

    return (small_board_winner(0, 0) == symbol &&
            small_board_winner(1, 1) == symbol &&
            small_board_winner(2, 2) == symbol) ||
           (small_board_winner(0, 2) == symbol &&
            small_board_winner(1, 1) == symbol &&
            small_board_winner(2, 0) == symbol);
}

bool ultimateBoard::is_draw(const bgf::Player<int>& player) const {
    if (is_win(player)) return false;
    return get_valid_moves(player.get_symbol()).empty();
}

std::unique_ptr<bgf::Board<int>> ultimateBoard::clone() const {
    return std::make_unique<ultimateBoard>(*this);
}

std::vector<bgf::Move<int>> ultimateBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    auto add_moves_from_board = [&](int small_row, int small_col) {
        if (small_board_winner(small_row, small_col) != BLANK ||
            is_small_board_full(small_row, small_col)) return;

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                const int row = small_row * 3 + r;
                const int col = small_col * 3 + c;
                if (board[row][col] == BLANK) {
                    moves.emplace_back(row, col, symbol);
                }
            }
        }
    };

    if (next_small_board != -1) {
        const int target_row = next_small_board / 3;
        const int target_col = next_small_board % 3;
        const bool target_closed =
            small_board_winner(target_row, target_col) != BLANK ||
            is_small_board_full(target_row, target_col);
        if (!target_closed) {
            add_moves_from_board(target_row, target_col);
            return moves;
        }
    }

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            add_moves_from_board(r, c);
        }
    }
    return moves;
}

ultimateConsoleUI::ultimateConsoleUI() : bgf::ConsoleUI<int>(2) {}
void ultimateConsoleUI::display_board_matrix(
    const std::vector<std::vector<int>>& matrix) const {
    if (matrix.empty() || matrix[0].empty()) return;

    std::cout << "\n      ";
    for (int col = 0; col < static_cast<int>(matrix[0].size()); ++col) {
        if (col > 0 && col % 3 == 0) std::cout << "|| ";
        std::cout << col << "  ";
    }
    std::cout << "\n    " << std::string(40, '-') << "\n";

    for (int row = 0; row < static_cast<int>(matrix.size()); ++row) {
        if (row > 0 && row % 3 == 0) {
            std::cout << "    " << std::string(40, '=') << "\n";
        }
        std::cout << row << " |";
        for (int col = 0; col < static_cast<int>(matrix[row].size()); ++col) {
            if (col > 0 && col % 3 == 0) std::cout << "||";
            const char mark = matrix[row][col] == 1 ? 'X' :
                              matrix[row][col] == 2 ? 'O' : ' ';
            std::cout << ' ' << mark << " |";
        }
        std::cout << '\n';
    }
    std::cout << std::endl;
}

std::array<std::shared_ptr<bgf::Player<int>>, 2> ultimateConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;
    const int symbols[2] = {1, 2};
    const std::string labels[2] = {"Player 1", "Player 2"};

    for (int i = 0; i < 2; ++i) {
        const std::string name = prompt_player_name(labels[i]);
        const bgf::PlayerType type = prompt_player_type(labels[i]);
        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<int>>(name, symbols[i]);
        } else if (type == bgf::PlayerType::AI) {
            players[i] = std::make_shared<ultimateMinimaxPlayer>(
                name, symbols[i], symbols[1 - i]);
        } else {
            players[i] = std::make_shared<bgf::Player<int>>(
                name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<int>> ultimateConsoleUI::get_human_move(
    const bgf::Player<int>& player) {
    const auto* board = player.get_board_ptr();
    if (!board) return std::nullopt;

    int row, col;
    while (true) {
        const auto legal_moves = board->get_valid_moves(player.get_symbol());
        if (legal_moves.empty()) return std::nullopt;

        std::cout << "\n" << player.get_name() << " (symbol "
                  << (player.get_symbol() == 1 ? 'X' : 'O')
                  << ") - legal cells: ";
        for (const auto& move : legal_moves) {
            std::cout << '(' << move.get_x() << ',' << move.get_y() << ") ";
        }
        std::cout << "\nEnter row and column: ";

        if (!(std::cin >> row >> col)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Enter two numbers.\n";
            continue;
        }

        const auto chosen = std::find_if(
            legal_moves.begin(), legal_moves.end(),
            [row, col](const bgf::Move<int>& move) {
                return move.get_x() == row && move.get_y() == col;
            });

        if (chosen != legal_moves.end()) return *chosen;
        std::cout << "That cell is not legal for the required small board. Try again.\n";
    }
}

ultimateMinimaxPlayer::ultimateMinimaxPlayer(
    std::string name, int symbol, int opponent_symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI),
      opp_symbol(opponent_symbol) {}

int ultimateMinimaxPlayer::evaluate_board(
    const bgf::Board<int>& state) const {
    const auto& cells = state.get_board_matrix();
    const int mine = symbol;
    const int theirs = opp_symbol;
    int score = 0;

    static constexpr int lines[8][6] = {
        {0,0,0,1,0,2}, {1,0,1,1,1,2}, {2,0,2,1,2,2},
        {0,0,1,0,2,0}, {0,1,1,1,2,1}, {0,2,1,2,2,2},
        {0,0,1,1,2,2}, {0,2,1,1,2,0}
    };

    auto mini_winner = [&](int br, int bc) {
        const int sr = br * 3;
        const int sc = bc * 3;
        for (const auto& line : lines) {
            const int a = cells[sr + line[0]][sc + line[1]];
            const int b = cells[sr + line[2]][sc + line[3]];
            const int c = cells[sr + line[4]][sc + line[5]];
            if (a != 0 && a == b && b == c) return a;
        }
        return 0;
    };
    auto mini_full = [&](int br, int bc) {
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                if (cells[br * 3 + r][bc * 3 + c] == 0) return false;
        return true;
    };

    int meta[3][3] = {};
    for (int br = 0; br < 3; ++br) {
        for (int bc = 0; bc < 3; ++bc) {
            const int winner = mini_winner(br, bc);
            if (winner == mine) {
                meta[br][bc] = mine;
                score += 300;
            } else if (winner == theirs) {
                meta[br][bc] = theirs;
                score -= 300;
            } else if (mini_full(br, bc)) {
                meta[br][bc] = -1; // tied small board blocks a meta-line
            } else {
                for (const auto& line : lines) {
                    int mine_count = 0;
                    int their_count = 0;
                    for (int k = 0; k < 3; ++k) {
                        const int cell = cells[br * 3 + line[k * 2]]
                                              [bc * 3 + line[k * 2 + 1]];
                        if (cell == mine) ++mine_count;
                        else if (cell == theirs) ++their_count;
                    }
                    if (their_count == 0 && mine_count > 0)
                        score += (mine_count == 2 ? 12 : 1);
                    else if (mine_count == 0 && their_count > 0)
                        score -= (their_count == 2 ? 14 : 1);
                }
            }
        }
    }

    for (const auto& line : lines) {
        int mine_count = 0;
        int their_count = 0;
        int tied_count = 0;
        for (int k = 0; k < 3; ++k) {
            const int value = meta[line[k * 2]][line[k * 2 + 1]];
            if (value == mine) ++mine_count;
            else if (value == theirs) ++their_count;
            else if (value == -1) ++tied_count;
        }
        if (tied_count == 0 && their_count == 0)
            score += (mine_count == 2 ? 150 : (mine_count == 1 ? 20 : 0));
        if (tied_count == 0 && mine_count == 0)
            score -= (their_count == 2 ? 170 : (their_count == 1 ? 22 : 0));
    }

    return score;
}

int ultimateMinimaxPlayer::minimax(
    const bgf::Board<int>& board, int depth, int alpha, int beta,
    bool is_maximizing) const {
    const bgf::Player<int> me("AI", symbol, bgf::PlayerType::AI);
    const bgf::Player<int> opponent("Opponent", opp_symbol, bgf::PlayerType::AI);

    if (board.is_win(me)) return 100000 + depth;
    if (board.is_win(opponent)) return -100000 - depth;
    if (board.is_draw(me)) return 0;
    if (depth == 0) return evaluate_board(board);

    const int current_symbol = is_maximizing ? symbol : opp_symbol;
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

std::optional<bgf::Move<int>> ultimateMinimaxPlayer::choose_move() {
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