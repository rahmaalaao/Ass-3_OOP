#include "Obstacles_Game.h"
#include <iostream>
#include <limits>
#include <random>

ObstaclesBoard::ObstaclesBoard()
    : bgf::Board<char>(6, 6, BLANK)
{
}

int ObstaclesBoard::count_empty_cells() const {
    int count = 0;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                ++count;
            }
        }
    }

    return count;
}

void ObstaclesBoard::add_obstacles(int count) {
    std::random_device rd;
    std::mt19937 gen(rd());

    for (int k = 0; k < count; ++k) {
        std::vector<std::pair<int, int>> empty_cells;

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == BLANK) {
                    empty_cells.push_back({i, j});
                }
            }
        }

        if (empty_cells.empty()) {
            break;
        }

        std::uniform_int_distribution<int> dist(
            0, static_cast<int>(empty_cells.size()) - 1
        );

        int index = dist(gen);

        int x = empty_cells[index].first;
        int y = empty_cells[index].second;

        board[x][y] = OBSTACLE;
    }
}

bool ObstaclesBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;

    if (n_moves % 2 == 0) {
        add_obstacles(2);
    }

    return true;
}

bool ObstaclesBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    int dx[] = {0, 1, 1, 1};
    int dy[] = {1, 0, 1, -1};

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {

            if (board[i][j] != s) {
                continue;
            }

            for (int d = 0; d < 4; ++d) {
                bool found = true;

                for (int k = 1; k < 4; ++k) {
                    int x = i + k * dx[d];
                    int y = j + k * dy[d];

                    if (!in_bounds(x, y) || board[x][y] != s) {
                        found = false;
                        break;
                    }
                }

                if (found) {
                    return true;
                }
            }
        }
    }

    return false;
}

bool ObstaclesBoard::is_draw(const bgf::Player<char>& player) const {
    return count_empty_cells() == 0 && !is_win(player);
}

std::vector<bgf::Move<char>> ObstaclesBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }

    return moves;
}

ObstaclesConsoleUI::ObstaclesConsoleUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> ObstaclesConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {

        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        case bgf::PlayerType::AI:
            std::cout << "Smart AI is not available in this game. Using Human instead.\n";
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );

        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(
                name, symbol, bgf::PlayerType::HUMAN
            );
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> ObstaclesConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;

    std::cout << "\n" << player.get_name() << " ("
              << player.get_symbol()
              << "), enter x and y (0 to 5): ";

    while (!(std::cin >> x >> y) ||
           x < 0 || x > 5 || y < 0 || y > 5) {

        std::cin.clear();

        std::cin.ignore(
            std::numeric_limits<std::streamsize>::max(), '\n'
        );

        std::cout << "Invalid input. Please enter two numbers between 0 and 5: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
