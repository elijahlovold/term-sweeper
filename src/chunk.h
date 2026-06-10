#include "tile.h"

#include <forward_list>
#include <xxhash.h>
#include <vector>
#include <optional>

using ChunkSeed = XXH64_hash_t;
// using ChunkSeed = ;

struct ChunkView {
    ChunkSeed seed;
    std::vector<std::vector<TileSprite>> tiles{};

    std::optional<TileSprite> GetTile(Vec2<size_t> pos) const {
        size_t size = GetSize();
        if (pos.x < 0 || static_cast<size_t>(pos.x) >= size
                || pos.y < 0 || static_cast<size_t>(pos.y) >= size) {
            return {};
        }
        return tiles[pos.x][pos.y];
    }

    size_t GetSize() const {
        return tiles.size();
    }
};

class Chunk {
public:
    struct Info {
        const size_t size;
        const size_t num_mines;
        size_t num_flagged;
        const ChunkSeed seed;
    };
    Chunk(size_t size, size_t num_mines, ChunkSeed seed);

    Info GetInfo() const { return info; }
    size_t GetSize() const { return info.size; }
    size_t GetNumMines() const { return info.num_mines; }

    ChunkView GetChunkView() const;
    std::optional<bool> Reveal(Vec2<size_t> pos, int recurse_deep=0);
    bool ToggleFlag(Vec2<size_t> pos);

    size_t GetNumMinesRemaining() const;
    bool ValidateCoords(Vec2<size_t> pos) const {
        const size_t size {GetSize()};
        return (pos.x < size && pos.y < size);
    }

    void AddActivePlayer(PlayerId player_id) {
        active_players.push_front(player_id);
    }
    void RemoveActivePlayer(PlayerId player_id) {
        active_players.remove(player_id);
    }
    const std::forward_list<PlayerId>& GetActivePlayers() const {
        return active_players;
    }

private:
    Info info;
    int max_reveal_recurse;

    size_t n_hidden;

    std::vector<Tile> flattened_board;
    std::vector<Tile*> board; // 2-D representation
    std::vector<Tile*> mines; // List of mines

    std::forward_list<PlayerId> active_players;
};

