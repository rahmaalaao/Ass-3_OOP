#pragma once

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <unordered_set>
class WordBoard : public bgf::Board<char>
{
private:
    static constexpr char BLANK = ' ';
    void load_dictionary();
    std::unordered_set<std::string> words;

public:
    WordBoard();

    bool update_board(const bgf::Move<char> &move) override;
    bool undo_move(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class WordMinimaxPlayer : public bgf::Player<char>
{
private:
    int minimax(bgf::Board<char> &simulation, int depth, bool myTurn,
                int alpha, int beta) const;

public:
    WordMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

class WordConsoleUI : public bgf::ConsoleUI<char>
{
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};
