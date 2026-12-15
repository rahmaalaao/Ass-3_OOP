#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class ultimateBoard : public bgf::Board<int> {
private:
    static constexpr int BLANK = 0;

    int next_small_board = -1;
    int small_board_winner(int row, int col) const;
    bool is_small_board_full(int row, int col) const;

public:
    ultimateBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class ultimateConsoleUI : public bgf::ConsoleUI<int> {
public:
    ultimateConsoleUI();

    void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};

class ultimateMinimaxPlayer : public bgf::Player<int> {
private:
    static constexpr int SEARCH_DEPTH = 3;
    int opp_symbol;

    int minimax(const bgf::Board<int>& board, int depth,
                int alpha, int beta, bool is_maximizing) const;
    int evaluate_board(const bgf::Board<int>& board) const;

public:
    ultimateMinimaxPlayer(std::string name, int symbol, int opp_symbol);
    std::optional<bgf::Move<int>> choose_move() override;
};