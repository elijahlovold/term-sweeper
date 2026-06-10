#pragma once

#include "board.h"
#include "player.h"
#include "utils.h"

#include <cstddef>
#include <string>
#include <variant>

// TODO: maybe wrap in a namespace
//
struct ClientInit {
    PlayerId player_id;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
    };
    static ClientInit deserialize(ReadBuffer& b) {
        return ClientInit {
            .player_id = b.read<PlayerId>()
        };
    }
};

struct ClientQuit {
    PlayerId player_id;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
    };
    static ClientQuit deserialize(ReadBuffer& b) {
        return ClientQuit {
            .player_id = b.read<PlayerId>()
        };
    }
};

struct ClientNewGame {
    PlayerId player_id;
    size_t size;
    size_t num_mines;
    BoardSeed seed;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(size);
        b.write(num_mines);
        b.write(seed);
    }
    static ClientNewGame deserialize(ReadBuffer& b) {
        return ClientNewGame {
            .player_id = b.read<PlayerId>(),
            .size = b.read<size_t>(),
            .num_mines = b.read<size_t>(),
            .seed = b.read<unsigned int>()
        };
    }
};

struct ClientLoad {
    PlayerId player_id;
    std::string file_name;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(file_name);
    }
    static ClientLoad deserialize(ReadBuffer& b) {
        return ClientLoad {
            .player_id = b.read<PlayerId>(),
            .file_name = b.read_string()
        };
    }
};

struct ClientSave {
    PlayerId player_id;
    std::string file_name;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(file_name);
    }
    static ClientSave deserialize(ReadBuffer& b) {
        return ClientSave {
            .player_id = b.read<PlayerId>(),
            .file_name = b.read_string()
        };
    }
};

struct ClientGetPlayers {
    PlayerId player_id;
    ChunkSeed chunk_s;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(chunk_s);
    }
    static ClientGetPlayers deserialize(ReadBuffer& b) {
        return ClientGetPlayers {
            .player_id = b.read<PlayerId>(),
            .chunk_s = b.read<ChunkSeed>()
        };
    }
};

struct ClientGetPlayerBoards {
    PlayerId player_id;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
    }
    static ClientGetPlayerBoards deserialize(ReadBuffer& b){
        return ClientGetPlayerBoards {
            .player_id = b.read<PlayerId>()
        };
    }
};

struct ClientSelectBoard {
    PlayerId player_id;
    BoardId board_id;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(board_id);
    }
    static ClientSelectBoard deserialize(ReadBuffer& b) {
        return ClientSelectBoard {
            .player_id = b.read<PlayerId>(),
            .board_id = b.read<BoardId>()
        };
    }
};

struct ClientGetChunk {
    PlayerId player_id;
    ChunkSeed chunk_s;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(chunk_s);
    }
    static ClientGetChunk deserialize(ReadBuffer& b) {
        return ClientGetChunk {
            .player_id = b.read<PlayerId>(),
            .chunk_s = b.read<ChunkSeed>()
        };
    }
};

struct ClientMovePlayer {
    PlayerId player_id;
    ChunkSeed chunk_s;
    Vec2<size_t> pos;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(chunk_s);
        b.write(pos);
    }
    static ClientMovePlayer deserialize(ReadBuffer& b) {
        return ClientMovePlayer {
            .player_id = b.read<PlayerId>(),
            .chunk_s = b.read<ChunkSeed>(),
            .pos = b.read<Vec2<size_t>>()
        };
    }
};

struct ClientReveal {
    PlayerId player_id;
    ChunkSeed chunk_s;
    Vec2<size_t> pos;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(chunk_s);
        b.write(pos);
    }
    static ClientReveal deserialize(ReadBuffer& b) {
        return ClientReveal {
            .player_id = b.read<PlayerId>(),
            .chunk_s = b.read<ChunkSeed>(),
            .pos = b.read<Vec2<size_t>>()
        };
    }
};

struct ClientToggleFlag {
    PlayerId player_id;
    ChunkSeed chunk_s;
    Vec2<size_t> pos;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(chunk_s);
        b.write(pos);
    }
    static ClientToggleFlag deserialize(ReadBuffer& b) {
        return ClientToggleFlag {
            .player_id = b.read<PlayerId>(),
            .chunk_s = b.read<ChunkSeed>(),
            .pos = b.read<Vec2<size_t>>()
        };
    }
};

using ClientRequest = std::variant<
    ClientInit,
    ClientQuit,
    ClientNewGame,
    ClientLoad,
    ClientSave,
    ClientGetPlayers,
    ClientGetPlayerBoards,
    ClientSelectBoard,
    ClientGetChunk,
    ClientMovePlayer,
    ClientReveal,
    ClientToggleFlag
>;

enum class ClientMsgType : uint8_t {
    INIT            = 0,
    QUIT            = 1,
    NewGame         = 2,
    Load            = 3,
    Save            = 4,
    GetPlayers      = 5,
    GetPlayerBoards = 6,
    SelectBoard     = 7,
    GetBoard        = 8,
    MovePlayer      = 9,
    Reveal          = 10,
    ToggleFlag      = 11,
};

void SerializeRequest(const ClientRequest& req, WriteBuffer& b);
ClientRequest DeserializeRequest(ReadBuffer& b);
