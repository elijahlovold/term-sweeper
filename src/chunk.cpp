#include "chunk.h"
#include "utils.h"
#include "config_controller.h"

#include <array>
#include <random>

constexpr int fbMaxRevealRecurse{1000};

constexpr std::array<Vec2<int>, 8> adjCoords {{
    {1,0}, {0,-1}, {-1,0}, {0,1}, {1,1}, {1,-1}, {-1,-1}, {-1,1}
}};


Chunk::Chunk(size_t size, size_t num_mines, ChunkSeed seed):
    info{size, num_mines, 0, seed}
{
    ConfigController& config = ConfigController::getInstance();
    max_reveal_recurse = config.getLong("SERVER?/BOARD", "max_reveal_recurse", fbMaxRevealRecurse);
    // allocate and initialize the board
    size_t size_n = size * size;
    flattened_board.reserve(size_n);
    board.resize(size);
    mines.resize(num_mines);
    for (size_t x{0}; x < size; ++x) {
        for (size_t y{0}; y < size; ++y) {
            size_t n_mine = x*size + y;
            flattened_board.emplace_back(n_mine < num_mines);
        }
        board[x] = &flattened_board[x*size];
    }
    n_hidden = size_n;

    std::array<uint32_t, 4> s = {
        uint32_t(seed.high64 >> 32),
        uint32_t(seed.high64),
        uint32_t(seed.low64 >> 32),
        uint32_t(seed.low64)
    };
    std::seed_seq seq {s.begin(), s.end()};
    std::mt19937 gen {seq};
    std::shuffle(flattened_board.begin(), flattened_board.end(), gen);

    // after shuffling, need to set the tile's coords and note the mines
    size_t mine_index {0};
    for (size_t x {0}; x < size; ++x) {
        for (size_t y {0}; y < size; ++y) {
            Tile& tile = board[x][y];
            tile.SetPos(Vec2{x, y});
            if (tile.IsMine()) {
                mines[mine_index++] = &tile;

                // delta through all 8 adjacent coords
                for (const Vec2<int>& adj : adjCoords) {
                    const size_t tar_x = x + adj.x;
                    const size_t tar_y = y + adj.y;
                    if (ValidateCoords({tar_x, tar_y})) {
                        board[tar_x][tar_y].IncNumAdjacent();
                    }
                }
            }
        }
    }
}

ChunkView Chunk::GetChunkView() const {
    ChunkView ret;
    ret.seed = info.seed;
    size_t size = GetSize();
    ret.tiles.reserve(GetSize());
    for (size_t r{0}; r < size; ++r) {
        ret.tiles[r].reserve(size);
        for (size_t c{0}; c < size; ++c) {
            ret.tiles[r][c] = board[r][c].GetSprite();
        }
    }
    return ret;
}

std::optional<bool> Chunk::Reveal(Vec2<size_t> pos, int recurse_deep) {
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
    if (n_hidden == info.num_mines) {
        for (Tile* mine: mines) {
            mine->SetFlagged(true);
        }
        return true;
    }
    // if empty, delta through all 8 adjacent coords
    if (tile.GetNumAdjacent() != 0) return {};
    for (const Vec2<int>& adj : adjCoords) {
        const Vec2<size_t> tar {pos + adj};
        if (ValidateCoords(tar) && !board[tar.x][tar.y].IsRevealed()) {
            std::optional<bool> res = Reveal(tar, recurse_deep + 1);
            if (res) {
                return *res;
            }
        }
    }
    return {};
}

bool Chunk::ToggleFlag(Vec2<size_t> pos) {
    if (!ValidateCoords(pos)) return false;
    if (board[pos.x][pos.y].IsFlagged()) {
        --info.num_flagged;
    } else {
        ++info.num_flagged;
    }
    board[pos.x][pos.y].ToggleFlagged();
    return true;
}

// Get the number of mines not flagged
size_t Chunk::GetNumMinesRemaining() const {
    size_t n_remaining { info.num_mines };
    for (const Tile* mine : mines) {
        if (mine->IsFlagged()){
            n_remaining -= 1;
        }
    }
    return n_remaining;
};
