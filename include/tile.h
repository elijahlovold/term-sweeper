#pragma once

#include "utils.h"
#include <ncpp/NotCurses.hh>
#include <notcurses/notcurses.h>

#define MINE_SPRITE '*'
#define MINE_COLOR 0xff0000

#define FLAGGED_SPRITE 'F'
#define FLAGGED_COLOR 0xdef204

#define HIDDEN_SPRITE '#'
#define WHITE 0xffffff

typedef struct {
    char symbol;
    uint32_t color;
} TileSprite;

inline constexpr uint32_t ADJ_COLORS[] = {
    0x0000ff, // 1 – blue
    0x008200, // 2 – green
    0xff0000, // 3 – red
    0x000084, // 4 – dark blue
    0x840000, // 5 – dark red
    0x008284, // 6 – cyan
    0x840084, // 7 – purple
    0x000000  // 8 – black
};

class Tile {
public:
    Tile(bool is_mine) {
        this->is_mine = is_mine;
        is_flagged = false;
        is_revealed = false;

        num_adjacent = 0;
    };

    TileSprite GetSprite() {
        char sprite = HIDDEN_SPRITE;
        uint32_t color = WHITE;

        if (!is_revealed) {
            if (is_flagged) {
                sprite = FLAGGED_SPRITE;
                color = FLAGGED_COLOR;
            }
        }
        else {
            if (is_mine) {
                sprite = MINE_SPRITE;
                color = MINE_COLOR;
            }
            else if (num_adjacent > 0 && num_adjacent < 9) {
                sprite = '0' + num_adjacent;
                color = ADJ_COLORS[num_adjacent - 1];
            }
            else {
                sprite = ' ';
            }
        }
        return TileSprite{sprite, color};
    }

    // GETTERS / SETTERS

    void SetPos(Vec2<size_t> pos) {
        this->pos = pos;
    }
    Vec2<size_t> GetPos() const { return pos; }

    int IsMine() { return is_mine; }

    void SetFlagged(bool is_flagged=true) { this->is_flagged = is_flagged; }
    void ToggleFlagged() { is_flagged = !is_flagged; }
    bool IsFlagged() { return is_flagged; }

    void Reveal() { is_revealed = true; }
    bool IsRevealed() { return is_revealed; }

    void IncNumAdjacent() { this->num_adjacent++; }
    int GetNumAdjacent() { return num_adjacent; }

private:
    Vec2<size_t> pos;

    bool is_mine;
    bool is_flagged;
    bool is_revealed;

    int num_adjacent;
};
