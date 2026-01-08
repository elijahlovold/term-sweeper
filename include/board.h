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

struct BoardView {
    BoardId id;
    Vec2<size_t> origin;
    std::vector<std::vector<TileSprite>> tiles{};

    BoardView() = default;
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

