#pragma once

#include "board.h"
#include "config_controller.h"
#include "utils.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// fallbacks, set first by config file
constexpr uint32_t fb_color {0xdddddd};
constexpr char fb_symbol_l {'['};
constexpr char fb_symbol_r {']'};

struct PlayerPos {
    ChunkSeed chunk_s;
    Vec2<size_t> chunk_pos;
};

struct PlayerSprite {
    char symbol_l;
    char symbol_r;
    uint32_t color;
};

struct PlayerView {
    PlayerId id;
    PlayerPos pos;
    PlayerSprite sprite;
};

using PlayersView = std::vector<PlayerView>;

class Player {
public:
    Player() = delete;
    Player(PlayerId id): id{id}, active_board{} {
        ConfigController& config = ConfigController::getInstance();
        sprite.color = config.getLong("SERVER/PLAYER", "color", fb_color);
        sprite.symbol_l = config.getChar("SERVER/PLAYER", "symbol_l", fb_symbol_l);
        sprite.symbol_r = config.getChar("SERVER/PLAYER", "symbol_r", fb_symbol_r);
    }

    void SetPosition(PlayerPos pos) { this->pos = pos; }
    inline PlayerPos GetPosition() const { return pos; }
    PlayerView GetPlayerView() const {
        return {id, GetPosition(), sprite};
    }

    void IncFlagged() { n_flags++; }
    void IncRevealed() { n_revealed++; }
    void IncMines() { n_mines++; }
    void SetActiveBoard(BoardId id) { active_board = id; }
    std::optional<BoardId> GetActiveBoard() const { return active_board; }

private:
    PlayerId id;
    std::optional<BoardId> active_board;

    PlayerPos pos;
    PlayerSprite sprite;

    int n_flags;
    int n_revealed;
    int n_mines;
};
