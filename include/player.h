#pragma once

#include "config_controller.h"
#include "utils.h"
#include "board.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// fallbacks, set first by config file
constexpr uint32_t fb_color {0xdddddd};
constexpr char fb_symbol_l {'['};
constexpr char fb_symbol_r {']'};

using PlayerId = uuid;

struct PlayerSprite {
    PlayerId id;
    Vec2<size_t> pos;

    char symbol_l;
    char symbol_r;
    uint32_t color;
};

using PlayersView = std::vector<PlayerSprite>;

class Player {
public:
    Player() = delete;
    Player(PlayerId id): id{id}, active_board{}, pos{0,0} {
        ConfigController& config = ConfigController::getInstance();
        color = config.getLong("SERVER/PLAYER", "color", fb_color);
        symbol_l = config.getChar("SERVER/PLAYER", "symbol_l", fb_symbol_l);
        symbol_r = config.getChar("SERVER/PLAYER", "symbol_r", fb_symbol_r);
    }

    void DeltaPlayer(Vec2<int> delta) { pos += delta; }
    void MovePlayer(Vec2<size_t> pos) { this->pos = pos; }

    PlayerSprite GetSprite() const {
        return PlayerSprite{id, pos, symbol_l, symbol_r, color};
    }
    inline Vec2<size_t> GetPos() const { return pos; }

    void IncFlagged() { n_flags++; }
    void IncRevealed() { n_revealed++; }
    void IncMines() { n_mines++; }
    void SetActiveBoard(BoardId id) { active_board = id; }
    std::optional<BoardId> GetActiveBoard() { return active_board; }

private:
    PlayerId id;
    std::optional<BoardId> active_board;

    Vec2<size_t> pos;

    char symbol_l;
    char symbol_r;
    uint32_t color;

    int n_flags;
    int n_revealed;
    int n_mines;
};
