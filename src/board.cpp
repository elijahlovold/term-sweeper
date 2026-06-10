#include "board.h"

#include "plog/Log.h"

#include <fstream>
#include <cstddef>
#include <optional>

ChunkSeed generate_chunk_seed(std::string x, std::string y, BoardSeed seed) {
    XXH3_state_t* st { XXH3_createState() };
    XXH3_64bits_reset_withSeed(st, seed);

    // XXH3_64bits_update(XXH3_state_t *statePtr, const void *input, size_t length);
    return XXH3_64bits_digest(st);
}

Board::Board(BoardId id, size_t n_chunks, size_t chunk_size,
             size_t mines_per_chunk, BoardSeed seed)
    : info{id, n_chunks, chunk_size, 0, 0}, seed(seed) {}

std::optional<Board> Board::FromFile(const std::string file_name) {
    // std::ifstream ifs(file_name);
    // if (!ifs.is_open()) {
    //     LOGD << "Failed to open file: " << file_name;
    //     return {};
    // }
    //
    // Info info;
    // unsigned int seed;
    // ifs.read(reinterpret_cast<char*>(&info), sizeof(info));
    // ifs >> seed;
    // Board board {info.id, info.size, info.n_mines, seed};
    // for (size_t i{}; i < info.n_players; ++i) {
    //     PlayerId p;
    //     ifs >> p;
    //     board.players.insert(p);
    // }
    //
    // return board;
    return {};
}

bool Board::SaveFile(const std::string file_name) const {
    // std::ofstream ofs(file_name);
    // if (!ofs.is_open()) {
    //     LOGD << "Failed to open file: " << file_name;
    //     return false;
    // }
    //
    // ofs.write(reinterpret_cast<char*>(&info), sizeof(info));
    // ofs << seed;
    // for (const PlayerId& p : players) {
    //     ofs << p;
    // }
    // return true;
    return false;
}

bool Board::AddPlayer(PlayerId id) {
    if (CheckPlayer(id)) return false;
    players.insert(id);
    info.n_players++;
    return true;
}

ChunkView Board::GetChunkView(ChunkSeed chunk_s) {
    return GetChunk(chunk_s).GetChunkView();
}

std::optional<bool> Board::Reveal(ChunkSeed chunk_s, Vec2<size_t> pos, int recurse_deep) {
    // TODO: figure out how this should work
    if (recurse_deep >= max_reveal_recurse) return {};

    Chunk& chunk {GetChunk(chunk_s)};
    chunk.Reveal(pos);

    return {};
}

bool Board::ToggleFlag(ChunkSeed chunk_s, Vec2<size_t> pos) {
    return GetChunk(chunk_s).ToggleFlag(pos);
}

// Get the number of mines not flagged
size_t Board::GetNumMinesRemaining() {
    if (IsInf()) return infChunks;

    const size_t n_gen_chunks { chunks.size() };
    const size_t n_ungen_remaining { (info.n_chunks - n_gen_chunks)*info.chunk_size };
    size_t n_gen_remaining { n_gen_chunks * info.chunk_size };
    for (const auto& chunk : chunks) {
        n_gen_remaining -= chunk.second.GetNumMinesRemaining();
    }
    return n_ungen_remaining + n_gen_remaining;
};
