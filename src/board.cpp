#include "board.h"
#include "config_controller.h"

#include <algorithm>
#include <array>
#include <random>
#include <cstddef>
#include <optional>

constexpr int fb_max_reveal_recurse{1000};

constexpr std::array<Vec2<int>, 8> adj_coords {{
    {1,0}, {0,-1}, {-1,0}, {0,1}, {1,1}, {1,-1}, {-1,-1}, {-1,1}
}};

Board::Board(BoardId id, Vec2<size_t> size, size_t num_mines, unsigned int seed) : 
    id{id}, size{size}, num_mines{num_mines}
{
    ConfigController& config = ConfigController::getInstance();
    max_reveal_recurse = config.getLong("SERVER?/BOARD", "max_reveal_recurse", fb_max_reveal_recurse);
    // allocate and initialize the board
    size_t size_n = size.x * size.y;
    flattened_board.reserve(size_n);
    board.resize(size.x);
    mines.resize(num_mines);
    for (size_t x{0}; x < size.x; x++) {
        for (size_t y{0}; y < size.y; y++) {
            size_t n_mine = x*size.y + y;
            flattened_board.emplace_back(n_mine < num_mines);
        }
        board[x] = &flattened_board[x*size.y];
    }
    n_hidden = size_n;

    std::mt19937 gen {seed};
    std::shuffle(flattened_board.begin(), flattened_board.end(), gen);

    // after shuffling, need to set the tile's coords and note the mines
    size_t mine_index {0};
    for (size_t x {0}; x < size.x; x++) {
        for (size_t y {0}; y < size.y; y++) {
            Tile& tile = board[x][y];
            tile.SetPos(Vec2{x, y});
            if (tile.IsMine()) {
                mines[mine_index++] = &tile;

                // delta through all 8 adjacent coords
                for (Vec2<int> adj : adj_coords) {
                    size_t tar_x = x + adj.x;
                    size_t tar_y = y + adj.y;
                    if (ValidateCoords(tar_x, tar_y)) {
                        board[tar_x][tar_y].IncNumAdjacent();
                    }
                }
            }
        }
    }
}

Board Board::FromFile([[maybe_unused]] std::string file_name) {
    Board foo{0, {12, 12}, 51, 3};

    return foo;
}

void Board::SaveFile([[maybe_unused]] std::string file_name) {

}

// Get the number of mines not flagged
size_t Board::GetNumMinesRemaining() {
    size_t n_remaining { num_mines };
    for (Tile* mine : mines) {
        if (mine->IsFlagged()){
            n_remaining -= 1;
        }
    }
    return n_remaining;
};

BoardView Board::GetBoardView() const {
    BoardView out;
    out.id = id;
    out.origin = {0,0};
    out.tiles.resize(size.x);
    for (size_t r{0}; r < size.x; r++) {
        out.tiles[r].resize(size.y);
        for (size_t c{0}; c < size.y; c++) {
            out.tiles[r][c] = board[r][c].GetSprite();
        }
    }
    return out;
}

BoardView Board::GetBoardView(Rect&& v) const {
    BoardView out;
    out.id = id;
    out.origin = v.pos;
    if (v.pos.x + v.size.x > size.x) v.size.x = size.x;
    if (v.pos.y + v.size.y > size.y) v.size.y = size.y;
    out.tiles.resize(v.size.x);
    for (size_t r{0}; r < v.size.x; r++) {
        out.tiles[r].resize(v.size.y);
        for (size_t c{0}; c < v.size.y; c++) {
            out.tiles[r][c] = board[v.pos.x+r][v.pos.y+c].GetSprite();
        }
    }
    return out;
}


std::optional<bool> Board::Reveal(Vec2<size_t> pos, int recurse_deep) {
    if (recurse_deep >= max_reveal_recurse) return {};
    if (!ValidateCoords(pos)) return {};

    Tile& tile = board[pos.x][pos.y];
    if (tile.IsRevealed()) {
        return {};
    }
    tile.Reveal();
    n_hidden--;
    if (tile.IsMine()) {
        for (Tile* mine: mines) {
            mine->Reveal();
        }
        return false;
    }
    if (n_hidden == num_mines) {
        for (Tile* mine: mines) {
            mine->SetFlagged(true);
        }
        return true;
    }
    // if empty, delta through all 8 adjacent coords
    if (tile.GetNumAdjacent() == 0) {
        for (int i {-1}; i <= 1; i++) {
            for (int j {-1}; j <= 1; j++) {
                Vec2<size_t> tar {pos + Vec2{i, j}};
                if (!(i == 0 && j == 0) && ValidateCoords(tar)
                    && !board[tar.x][tar.y].IsRevealed())
                {
                    std::optional<bool> res = Reveal(tar, recurse_deep + 1);
                    if (res) {
                        return *res;
                    }
                }
            }
        }
    }
    return {};
}

bool Board::ToggleFlag(Vec2<size_t> pos) {
    if (!ValidateCoords(pos)) return false;
    board[pos.x][pos.y].ToggleFlagged();
    return true;
}
