#define NOMINMAX
#include <windows.h>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "4x4_Game.h"
#include "5x5_tic_tac_toe.h"
#include "Diamond.h"
#include "Four_in_a_row.h"
#include "misere.h"
#include "numrical.h"
#include "Obstacles_Game.h"
#include "Pyramid_Game.h"
#include "SUS.h"
#include "ultimate.h"
#include "word_Game.h"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
constexpr int GAME_PICKER_ID = 10;
constexpr int MODE_PICKER_ID = 11;
constexpr int START_BUTTON_ID = 12;
constexpr int STATUS_ID = 13;
constexpr int GRID_FIRST_ID = 1000;
constexpr int TOKEN_FIRST_ID = 5000;

HWND g_window = nullptr;
HWND g_gamePicker = nullptr;
HWND g_modePicker = nullptr;
HWND g_status = nullptr;
std::vector<HWND> g_cells;
std::vector<HWND> g_tokenButtons;
std::vector<HWND> g_axisLabels;
int g_tokenTop = 740;

struct GameInfo {
    const wchar_t* name;
};

const std::vector<GameInfo> GAMES = {
    {L"Classic X-O"}, {L"SUS"}, {L"Four in a Row"},
    {L"5x5 Tic-Tac-Toe"}, {L"Word Game"}, {L"Misere XO"},
    {L"Diamond"}, {L"4x4 Tic-Tac-Toe"}, {L"Pyramid"},
    {L"Numerical Tic-Tac-Toe"}, {L"Obstacles XO"},
    {L"Ultimate Tic-Tac-Toe"}
};

class GameSession {
public:
    virtual ~GameSession() = default;
    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual std::wstring cell_text(int row, int col) const = 0;
    virtual bool cell_is_playable(int row, int col) const = 0;
    virtual bool finished() const = 0;
    virtual std::wstring status_text() const = 0;
    virtual bool select_cell(int row, int col) = 0;
    virtual std::vector<std::wstring> available_tokens() const = 0;
    virtual bool choose_token(int index) = 0;
};

template <typename T>
std::wstring to_wide(T value) {
    return std::to_wstring(value);
}

template <>
std::wstring to_wide<char>(char value) {
    if (value == ' ' || value == '\0') return L" ";
    return std::wstring(1, static_cast<wchar_t>(value));
}

template <typename T>
class TypedSession final : public GameSession {
    using Board = bgf::Board<T>;
    using Move = bgf::Move<T>;

    std::shared_ptr<Board> board_;
    std::shared_ptr<bgf::Player<T>> p1_;
    std::shared_ptr<bgf::Player<T>> p2_;
    std::unique_ptr<bgf::GameEngine<T>> game_;
    bool integer_symbols_as_xo_ = false;
    std::optional<std::pair<int, int>> selected_origin_;
    std::vector<Move> pending_moves_;
    std::wstring prompt_;

    std::vector<Move> current_moves() const {
        return game_->get_board().get_valid_moves(game_->get_current_player().get_symbol());
    }

    bool has_origin_moves(const std::vector<Move>& moves) const {
        return std::any_of(moves.begin(), moves.end(), [](const Move& move) {
            return move.has_origin();
        });
    }

    bool apply_move(const Move& move) {
        pending_moves_.clear();
        selected_origin_.reset();
        prompt_.clear();
        if (!game_->submit_move(move)) return false;
        while (game_->get_status() == bgf::GameStatus::IN_PROGRESS &&
               game_->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            if (!game_->step_ai()) break;
        }
        return true;
    }

public:
    TypedSession(std::shared_ptr<Board> board, T first_symbol, T second_symbol,
                 int mode, bool integer_symbols_as_xo,
                 std::shared_ptr<bgf::Player<T>> smart_opponent = nullptr)
        : board_(std::move(board)), integer_symbols_as_xo_(integer_symbols_as_xo) {
        p1_ = std::make_shared<bgf::Player<T>>("Player 1", first_symbol,
                                               bgf::PlayerType::HUMAN);
        if (mode == 2 && smart_opponent) {
            p2_ = std::move(smart_opponent);
        } else if (mode != 0) {
            p2_ = std::make_shared<bgf::RandomPlayer<T>>("Computer", second_symbol);
        } else {
            p2_ = std::make_shared<bgf::Player<T>>("Player 2", second_symbol,
                                                   bgf::PlayerType::HUMAN);
        }
        game_ = std::make_unique<bgf::GameEngine<T>>(
            board_, std::array<std::shared_ptr<bgf::Player<T>>, 2>{p1_, p2_}, nullptr);
    }

    int rows() const override { return game_->get_board().get_rows(); }
    int columns() const override { return game_->get_board().get_columns(); }

    std::wstring cell_text(int row, int col) const override {
        T value = game_->get_board().get_display_matrix()[row][col];
        if constexpr (std::is_same_v<T, int>) {
            if (value == 0) {
                if (integer_symbols_as_xo_ && cell_is_playable(row, col)) return L"·";
                return L" ";
            }
            if (integer_symbols_as_xo_) {
                if (value == 1) return L"X";
                if (value == 2) return L"O";
                return L" ";
            }
        }
        return to_wide<T>(value);
    }

    bool cell_is_playable(int row, int col) const override {
        if (finished()) return false;
        const auto moves = current_moves();
        if (has_origin_moves(moves)) {
            if (selected_origin_) {
                return std::any_of(moves.begin(), moves.end(), [&](const Move& move) {
                    auto origin = move.get_origin();
                    return origin && origin->first == selected_origin_->first &&
                           origin->second == selected_origin_->second &&
                           move.get_x() == row && move.get_y() == col;
                });
            }
            return std::any_of(moves.begin(), moves.end(), [&](const Move& move) {
                auto origin = move.get_origin();
                return origin && origin->first == row && origin->second == col;
            });
        }
        return std::any_of(moves.begin(), moves.end(), [&](const Move& move) {
            return move.get_x() == row && move.get_y() == col;
        });
    }

    bool finished() const override {
        return game_->get_status() != bgf::GameStatus::IN_PROGRESS;
    }

    std::wstring status_text() const override {
        if (!prompt_.empty()) return prompt_;
        if (finished()) {
            const auto message = game_->get_status_message();
            return std::wstring(message.begin(), message.end());
        }
        const auto& player = game_->get_current_player();
        const auto name = player.get_name();
        std::wstring text(name.begin(), name.end());
        text += L"'s turn (";
        if constexpr (std::is_same_v<T, int>) {
            text += integer_symbols_as_xo_ ? (player.get_symbol() == 1 ? L"X" : L"O")
                                           : to_wide<T>(player.get_symbol());
        } else {
            text += to_wide<T>(player.get_symbol());
        }
        text += L")";
        if (has_origin_moves(current_moves())) text += selected_origin_ ? L" — choose destination" : L" — choose a piece";
        if (integer_symbols_as_xo_) {
            if (game_->get_board().get_n_moves() == 0) {
                text += L" | First move: any cell, rows/columns 0-8";
            } else {
                text += L" | Playable cells: ";
                bool first = true;
                for (const auto& move : current_moves()) {
                    const std::wstring cell = L"(" + std::to_wstring(move.get_x()) + L"," +
                                              std::to_wstring(move.get_y()) + L")";
                    const auto tail = text.find(L" | Playable cells: ");
                    if (!first && text.substr(tail + 19).find(cell) != std::wstring::npos) continue;
                    if (!first) text += L" ";
                    text += cell;
                    first = false;
                }
                text += L"  (• marks these cells)";
            }
        }
        return text;
    }

    bool select_cell(int row, int col) override {
        if (finished()) return false;
        auto moves = current_moves();
        if (moves.empty()) return false;

        if (has_origin_moves(moves)) {
            if (!selected_origin_) {
                auto piece = std::find_if(moves.begin(), moves.end(), [&](const Move& move) {
                    auto origin = move.get_origin();
                    return origin && origin->first == row && origin->second == col;
                });
                if (piece == moves.end()) return false;
                selected_origin_ = std::make_pair(row, col);
                prompt_ = L"Select the destination cell.";
                return true;
            }
            auto selected = std::find_if(moves.begin(), moves.end(), [&](const Move& move) {
                auto origin = move.get_origin();
                return origin && origin->first == selected_origin_->first &&
                       origin->second == selected_origin_->second &&
                       move.get_x() == row && move.get_y() == col;
            });
            if (selected == moves.end()) {
                selected_origin_.reset();
                prompt_ = L"Choose one of the highlighted pieces.";
                return true;
            }
            return apply_move(*selected);
        }

        pending_moves_.clear();
        for (const auto& move : moves) {
            if (move.get_x() == row && move.get_y() == col) pending_moves_.push_back(move);
        }
        if (pending_moves_.empty()) return false;
        if (pending_moves_.size() == 1) return apply_move(pending_moves_.front());
        prompt_ = L"Choose the number or letter for this cell.";
        return true;
    }

    std::vector<std::wstring> available_tokens() const override {
        std::vector<std::wstring> result;
        for (const auto& move : pending_moves_) {
            auto token = to_wide<T>(move.get_symbol());
            if (std::find(result.begin(), result.end(), token) == result.end()) result.push_back(token);
        }
        return result;
    }

    bool choose_token(int index) override {
        if (index < 0 || index >= static_cast<int>(pending_moves_.size())) return false;
        return apply_move(pending_moves_[index]);
    }
};

std::unique_ptr<GameSession> make_game(int choice, int mode) {
    switch (choice) {
    case 0: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<XOMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<XOBoard>(), 'X', 'O', mode, false, ai);
    }
    case 1: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<SUSMinimaxPlayer>("Smart AI", 'U');
        return std::make_unique<TypedSession<char>>(std::make_shared<SUSBoard>(), 'S', 'U', mode, false, ai);
    }
    case 2: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<FourInARowMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<FourInARowBoard>(), 'X', 'O', mode, false, ai);
    }
    case 3: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<FiveMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<FiveBoard>(), 'X', 'O', mode, false, ai);
    }
    case 4: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<WordMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<WordBoard>(), 'X', 'O', mode, false, ai);
    }
    case 5: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<misereMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<MisereBoard>(), 'X', 'O', mode, false, ai);
    }
    case 6: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<diamondMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<DiamondBoard>(), 'X', 'O', mode, false, ai);
    }
    case 7: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<FourByFourMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<FourByFourBoard>(), 'X', 'O', mode, false, ai);
    }
    case 8: {
        std::shared_ptr<bgf::Player<char>> ai;
        if (mode == 2) ai = std::make_shared<PyramidMinimaxPlayer>("Smart AI", 'O');
        return std::make_unique<TypedSession<char>>(std::make_shared<PyramidBoard>(), 'X', 'O', mode, false, ai);
    }
    case 9: {
        std::shared_ptr<bgf::Player<int>> ai;
        if (mode == 2) ai = std::make_shared<NumericalMinimaxPlayer>("Smart AI", 2);
        return std::make_unique<TypedSession<int>>(std::make_shared<NumericalBoard>(), 1, 2, mode, false, ai);
    }
    case 10:
        // This game has no Smart AI player in the project yet, so that mode uses random moves.
        return std::make_unique<TypedSession<char>>(std::make_shared<ObstaclesBoard>(), 'X', 'O', mode == 2 ? 1 : mode, false);
    case 11: {
        std::shared_ptr<bgf::Player<int>> ai;
        if (mode == 2) ai = std::make_shared<ultimateMinimaxPlayer>("Smart AI", 2, 1);
        return std::make_unique<TypedSession<int>>(std::make_shared<ultimateBoard>(), 1, 2, mode, true, ai);
    }
    default: return nullptr;
    }
}

std::unique_ptr<GameSession> g_session;

void clear_tokens() {
    for (HWND button : g_tokenButtons) DestroyWindow(button);
    g_tokenButtons.clear();
}

void refresh() {
    if (!g_session) return;
    SetWindowTextW(g_status, g_session->status_text().c_str());
    const int columns = g_session->columns();
    for (int row = 0; row < g_session->rows(); ++row) {
        for (int col = 0; col < columns; ++col) {
            const int index = row * columns + col;
            SetWindowTextW(g_cells[index], g_session->cell_text(row, col).c_str());
            EnableWindow(g_cells[index], g_session->cell_is_playable(row, col));
        }
    }

    clear_tokens();
    const auto tokens = g_session->available_tokens();
    const int left = 28;
    const int top = g_tokenTop;
    const int buttonWidth = 42;
    for (int i = 0; i < static_cast<int>(tokens.size()); ++i) {
        int x = left + (i % 13) * (buttonWidth + 5);
        int y = top + (i / 13) * 42;
        HWND button = CreateWindowW(L"BUTTON", tokens[i].c_str(),
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            x, y, buttonWidth, 34, g_window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(TOKEN_FIRST_ID + i)),
            nullptr, nullptr);
        g_tokenButtons.push_back(button);
    }
}

void destroy_grid() {
    clear_tokens();
    for (HWND cell : g_cells) DestroyWindow(cell);
    g_cells.clear();
    for (HWND label : g_axisLabels) DestroyWindow(label);
    g_axisLabels.clear();
}

void start_selected_game() {
    int choice = static_cast<int>(SendMessageW(g_gamePicker, CB_GETCURSEL, 0, 0));
    if (choice < 0) return;
    int mode = static_cast<int>(SendMessageW(g_modePicker, CB_GETCURSEL, 0, 0));
    try {
        auto session = make_game(choice, mode);
        if (!session) return;
        destroy_grid();
        g_session = std::move(session);

        const int cols = g_session->columns();
        const int rows = g_session->rows();
        const int screenHeight = GetSystemMetrics(SM_CYSCREEN);
        const int fittedCellSize = (screenHeight - 250) / std::max(rows, cols);
        const int cellSize = std::max(42, std::min(70, fittedCellSize));
        const int startX = 52;
        const int startY = 122;
        g_tokenTop = startY + rows * cellSize + 12;
        for (int col = 0; col < cols; ++col) {
            const std::wstring label = std::to_wstring(col);
            g_axisLabels.push_back(CreateWindowW(L"STATIC", label.c_str(),
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                startX + col * cellSize, startY - 23, cellSize - 3, 20,
                g_window, nullptr, nullptr, nullptr));
        }
        for (int row = 0; row < rows; ++row) {
            const std::wstring label = std::to_wstring(row);
            g_axisLabels.push_back(CreateWindowW(L"STATIC", label.c_str(),
                WS_VISIBLE | WS_CHILD | SS_CENTER,
                startX - 24, startY + row * cellSize + 18, 20, 22,
                g_window, nullptr, nullptr, nullptr));
            for (int col = 0; col < cols; ++col) {
                HWND cell = CreateWindowW(L"BUTTON", L" ",
                    WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                    startX + col * cellSize, startY + row * cellSize,
                    cellSize - 3, cellSize - 3, g_window,
                    reinterpret_cast<HMENU>(static_cast<INT_PTR>(GRID_FIRST_ID + row * cols + col)),
                    nullptr, nullptr);
                g_cells.push_back(cell);
            }
        }
        refresh();
    } catch (const std::exception& error) {
        std::string message = error.what();
        MessageBoxA(g_window, message.c_str(), "Could not start game", MB_OK | MB_ICONERROR);
    }
}

LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_CREATE) {
        g_window = hwnd;
        CreateWindowW(L"STATIC", L"Game", WS_VISIBLE | WS_CHILD,
            28, 20, 55, 24, hwnd, nullptr, nullptr, nullptr);
        g_gamePicker = CreateWindowW(L"COMBOBOX", L"", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            85, 16, 250, 260, hwnd, reinterpret_cast<HMENU>(GAME_PICKER_ID), nullptr, nullptr);
        for (const auto& game : GAMES) SendMessageW(g_gamePicker, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(game.name));
        SendMessageW(g_gamePicker, CB_SETCURSEL, 0, 0);

        CreateWindowW(L"STATIC", L"Mode", WS_VISIBLE | WS_CHILD,
            355, 20, 48, 24, hwnd, nullptr, nullptr, nullptr);
        g_modePicker = CreateWindowW(L"COMBOBOX", L"", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            405, 16, 200, 90, hwnd, reinterpret_cast<HMENU>(MODE_PICKER_ID), nullptr, nullptr);
        SendMessageW(g_modePicker, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Two players"));
        SendMessageW(g_modePicker, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Play vs random computer"));
        SendMessageW(g_modePicker, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Play vs Smart AI"));
        SendMessageW(g_modePicker, CB_SETCURSEL, 0, 0);

        CreateWindowW(L"BUTTON", L"Start / New Game", WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            625, 15, 145, 32, hwnd, reinterpret_cast<HMENU>(START_BUTTON_ID), nullptr, nullptr);
        g_status = CreateWindowW(L"STATIC", L"Choose a game and press Start.",
            WS_VISIBLE | WS_CHILD, 28, 65, 850, 28, hwnd,
            reinterpret_cast<HMENU>(STATUS_ID), nullptr, nullptr);
        return 0;
    }
    if (message == WM_COMMAND) {
        const int id = LOWORD(wParam);
        if (id == START_BUTTON_ID) {
            start_selected_game();
            return 0;
        }
        if (id >= TOKEN_FIRST_ID && id < TOKEN_FIRST_ID + 100) {
            if (g_session) g_session->choose_token(id - TOKEN_FIRST_ID);
            refresh();
            return 0;
        }
        if (id >= GRID_FIRST_ID && g_session) {
            int index = id - GRID_FIRST_ID;
            int cols = g_session->columns();
            if (index >= 0 && index < g_session->rows() * cols) {
                g_session->select_cell(index / cols, index % cols);
                refresh();
            }
            return 0;
        }
    }
    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}
} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    const wchar_t className[] = L"FCAIBoardGamesWindow";
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = window_proc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = className;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    if (!RegisterClassW(&windowClass)) return 1;

    const int windowWidth = std::min(1000, GetSystemMetrics(SM_CXSCREEN) - 40);
    const int windowHeight = std::min(880, GetSystemMetrics(SM_CYSCREEN) - 48);
    HWND hwnd = CreateWindowW(className, L"FCAI Board Games",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, windowWidth, windowHeight,
        nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, showCommand);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
