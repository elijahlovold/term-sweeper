#pragma once

#include "tile.h"
#include "utils.h"

#include <vector>
#include <optional>

struct Rect {
    Vec2<size_t> pos;
    Vec2<size_t> size;
};

using BoardId = uuid;

// todo: make a class
struct BoardView {
    BoardId id;
    Vec2<size_t> origin;
    std::vector<std::vector<TileSprite>> tiles{};

    BoardView() = default;

    std::optional<TileSprite> GetTile(Vec2<size_t> pos) const {
        Vec2<long long> tar {static_cast<Vec2<long long>>(pos - origin)};
        Vec2<size_t> size = GetSize();
        if (tar.x < 0 || static_cast<size_t>(tar.x) >= size.x
                || tar.y < 0 || static_cast<size_t>(tar.y) >= size.y) {
            return {};
        }
        return tiles[tar.x][tar.y];
    }

    Vec2<size_t> GetOrigin() const { return origin; }
    Vec2<size_t> GetBounds() const {
        Vec2<size_t> rec {origin + GetSize() - Vec2<size_t>{1,1}};
        return rec;
    }

    Vec2<size_t> GetSize() const {
        // returns size_x, size_y 
        if (tiles.size() == 0) return {0, 0};
        return {tiles.size(), tiles[0].size()};
    }
};

class Board {
public:
    Board(BoardId id, Vec2<size_t> size, size_t num_mines, unsigned int seed);

    static Board FromFile(std::string file_name);
    void SaveFile(std::string file_name);

    Vec2<size_t> GetSize() { return size; }
    size_t GetNumMines() { return num_mines; }
    BoardView GetBoardView() const;
    BoardView GetBoardView(Rect&& v) const;
    BoardId GetId() { return id; }

    std::optional<bool> Reveal(Vec2<size_t> pos, int recurse_deep=0);
    bool ToggleFlag(Vec2<size_t> pos);

    bool ValidateCoords(Vec2<size_t> pos) {
        return (pos.x < size.x && pos.y < size.y);
    }
    bool ValidateCoords(size_t x, size_t y) {
        return (x < size.x && y < size.y);
    }

private:
    BoardId id;

    Vec2<size_t> size;
    size_t num_mines;
    size_t n_hidden;

    int max_reveal_recurse;

    std::vector<Tile> flattened_board;
    std::vector<Tile*> board; // 2-D representation
    std::vector<Tile*> mines; // List of mines

    size_t GetNumMinesRemaining();
};

