#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <vector>
using namespace std;

// Class 1: The Game Board (inherits from bgf::Board<int>)
class NumericalBoard : public bgf::Board<int> {
private:
    set<int> used_numbers; // Stores numbers (1-9) that were already played

public:
    NumericalBoard();

    bool update_board(const bgf::Move<int>& move) override;
    bool is_win(const bgf::Player<int>& player) const override;
    bool is_draw(const bgf::Player<int>& player) const override;

    // Needed so bgf::RandomPlayer can automatically pick valid moves
    vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

// Class 2: The Console Interface (inherits from bgf::ConsoleUI<int>)
class NumericalUI : public bgf::ConsoleUI<int> {
public:
    NumericalUI();

    array<shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};