#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
    std::set<int> used_numbers;

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;
    std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalMinimaxPlayer : public bgf::Player<int> {
private:
    static constexpr int SEARCH_DEPTH = 3;
    int opponent_symbol() const;
    int evaluate_board(const bgf::Board<int>& board, bool is_maximizing) const;
    int minimax(const bgf::Board<int>& board, int depth, int alpha,
                int beta, bool is_maximizing) const;

public:
    NumericalMinimaxPlayer(std::string name, int symbol);
    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalUI : public bgf::ConsoleUI<int> {
public:
    NumericalUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};