#pragma once

#include "utils.h"
#include "chunk.h"

#include <xxhash.h>
#include <unordered_set>
#include <unordered_map>
#include <optional>

constexpr size_t infChunks(-1);

using BoardSeed = XXH64_hash_t;

ChunkSeed generate_chunk_seed(std::string x, std::string y, BoardSeed seed);

class Board {
public:
    // Info slice
    struct Info {
        const BoardId id;
        const size_t n_chunks;
        const size_t chunk_size;
        const size_t mines_per_chunk;
        size_t n_flagged;
        size_t n_players;
    };
    Board(BoardId id, size_t n_chunks, size_t chunk_size,
          size_t mines_per_chunk, BoardSeed seed);

    static std::optional<Board> FromFile(const std::string file_name);
    bool SaveFile(const std::string file_name) const;

    bool AddPlayer(PlayerId id);
    bool CheckPlayer(PlayerId id) const { return players.contains(id); };

    Info GetInfo() const { return info; }
    size_t GetSize() const { return info.n_chunks * info.chunk_size; }
    size_t GetNumMines() const { return info.n_chunks * info.mines_per_chunk; }
    BoardId GetId() const { return info.id; }

    void ClearChunkPlayer(ChunkSeed chunk_s, PlayerId p) {
        GetChunk(chunk_s).RemoveActivePlayer(p);
    }
    void SetChunkPlayer(ChunkSeed chunk_s, PlayerId p) {
        GetChunk(chunk_s).AddActivePlayer(p);
    }

    const std::forward_list<PlayerId>& ChunkGetActivePlayers(ChunkSeed chunk_s) {
        return GetChunk(chunk_s).GetActivePlayers();
    }

    ChunkView GetChunkView(ChunkSeed chunk_s);
    std::optional<bool> Reveal(ChunkSeed chunk_s, Vec2<size_t> pos, int recurse_deep=0);
    bool ToggleFlag(ChunkSeed chunk_s, Vec2<size_t> pos);

    bool IsInf() const { return info.n_chunks == infChunks; }

private:
    Info info;
    const BoardSeed seed;
    size_t n_hidden;

    int max_reveal_recurse;

    std::unordered_set<PlayerId> players;
    std::unordered_map<ChunkSeed, Chunk> chunks;

    size_t GetNumMinesRemaining();

    bool HasChunk(ChunkSeed chunk_s) const { return chunks.contains(chunk_s); }
    Chunk& GetChunk(ChunkSeed chunk_s) {
        if (!HasChunk(chunk_s)) {
            chunks.insert(
                {chunk_s, {info.chunk_size, info.mines_per_chunk, chunk_s}}
            );
        }
        return chunks.at(chunk_s);
    }
};

