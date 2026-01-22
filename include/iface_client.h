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
    // TODO: add some form of id
    void serialize([[maybe_unused]] WriteBuffer& b) const {};
};

struct ClientQuit {
    void serialize([[maybe_unused]] WriteBuffer& b) const {};
};

struct ClientNewGame {
    PlayerId player_id;
    Vec2<size_t> size;
    size_t num_mines;
    unsigned int seed;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(size);
        b.write(num_mines);
        b.write(seed);
    }
    static ClientNewGame deserialize(ReadBuffer& b) {
        return ClientNewGame {b.read<PlayerId>(), b.read<Vec2<size_t>>(),
            b.read<size_t>(), b.read<unsigned int>()};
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
        return ClientLoad {b.read<PlayerId>(), b.read_string()};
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
        return ClientSave {b.read<PlayerId>(), b.read_string()};
    }
};

struct ClientGetPlayers {
    int bar;

    void serialize(WriteBuffer& b) const {
        b.write(bar);
    }
    static ClientGetPlayers deserialize(ReadBuffer& b) {
        return ClientGetPlayers {b.read<int>()};
    }
};

struct ClientGetPlayerBoards {
    PlayerId player_id;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
    }
    static ClientGetPlayerBoards deserialize(ReadBuffer& b) {
        return ClientGetPlayerBoards {b.read<PlayerId>()};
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
        return ClientSelectBoard {b.read<PlayerId>(), b.read<BoardId>()};
    }
};

struct ClientGetBoard {
    PlayerId player_id;
    BoardId board_id;
    Vec2<size_t> pos;
    Vec2<size_t> size;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(board_id);
        b.write(pos);
        b.write(size);
    }
    static ClientGetBoard deserialize(ReadBuffer& b) {
        return ClientGetBoard {b.read<PlayerId>(), b.read<BoardId>(), 
            b.read<Vec2<size_t>>(), b.read<Vec2<size_t>>()};
    }
};

struct ClientDeltaPlayer {
    PlayerId player_id;
    Vec2<int> delta;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(delta);
    }
    static ClientDeltaPlayer deserialize(ReadBuffer& b) {
        return ClientDeltaPlayer {b.read<PlayerId>(), b.read<Vec2<int>>()};
    }
};

struct ClientMovePlayer {
    PlayerId player_id;
    Vec2<size_t> pos;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(pos);
    }
    static ClientMovePlayer deserialize(ReadBuffer& b) {
        return ClientMovePlayer {b.read<PlayerId>(), b.read<Vec2<size_t>>()};
    }
};

struct ClientReveal {
    PlayerId player_id;
    Vec2<size_t> pos;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(pos);
    }
    static ClientReveal deserialize(ReadBuffer& b) {
        return ClientReveal {b.read<PlayerId>(), b.read<Vec2<size_t>>()};
    }
};

struct ClientToggleFlag {
    PlayerId player_id;
    Vec2<size_t> pos;

    void serialize(WriteBuffer& b) const {
        b.write(player_id);
        b.write(pos);
    }
    static ClientToggleFlag deserialize(ReadBuffer& b) {
        return ClientToggleFlag {b.read<PlayerId>(), b.read<Vec2<size_t>>()};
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
    ClientGetBoard,
    ClientDeltaPlayer,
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
    DeltaPlayer     = 9,
    MovePlayer      = 10,
    Reveal          = 11,
    ToggleFlag      = 12,
};

void SerializeRequest(const ClientRequest& req, WriteBuffer& b);
ClientRequest DeserializeRequest(ReadBuffer& b);
