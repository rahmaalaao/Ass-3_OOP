#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set>
#include <vector>
using namespace std;

class SUSBoard : public bgf::Board<char>
{
private:
    int s_score = 0;
    int u_score = 0;

    int count_sus(int r, int c) const;

public:
    SUSBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;
    unique_ptr<bgf::Board<char>> clone() const override;
    int get_score(char symbol) const
    {
        return (symbol == 'S') ? s_score : u_score;
    }
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    bool is_lose(const bgf::Player<char> &player) const override;

    vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSMinimaxPlayer : public bgf::Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char> &sim_board, bool is_maximizing) const;

public:
     SUSMinimaxPlayer(std::string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};

class SUSUI : public bgf::ConsoleUI<char>
{
public:
    SUSUI();

    array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};
