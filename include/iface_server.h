#pragma once

#include "player.h"
#include "board.h"
#include "tile.h"

#include <cstdint>
#include <variant>

// TODO: maybe wrap in a namespace

struct ServerGeneric {
    bool success;

    void serialize(WriteBuffer& b) const {
        b.write(success);
    }
    static ServerGeneric deserialize(ReadBuffer& b) {
        return ServerGeneric {b.read<bool>()};
    }
};

struct ServerBoard {
    BoardView board;

    void serialize(WriteBuffer& b) const {
        b.write(board.id);
        b.write(board.origin);
        b.write(board.tiles);
    }
    static ServerBoard deserialize(ReadBuffer& b) {
        BoardView board{};
        board.id = b.read<BoardId>();
        board.origin = b.read<Vec2<size_t>>();
        board.tiles = b.read_vector2d<TileSprite>();
        return ServerBoard {std::move(board)};
    }
};

struct ServerPlayers {
    PlayersView players;

    void serialize(WriteBuffer& b) const {
        b.write(players);
    }
    static ServerPlayers deserialize(ReadBuffer& b) {
        PlayersView players = b.read_vector<PlayerSprite>();
        return ServerPlayers {std::move(players)};
    }
};

struct ServerGameEnd {
    bool won;

    void serialize(WriteBuffer& b) const {
        b.write(won);
    }
    static ServerGeneric deserialize(ReadBuffer& b) {
        return ServerGeneric {b.read<bool>()};
    }
};

using ServerResponse = std::variant<
    ServerGeneric,
    ServerBoard,
    ServerPlayers,
    ServerGameEnd
>;

enum class ServerMsgType : uint8_t {
    Generic = 0,
    Board   = 1,
    Players = 2,
    GameEnd = 3
};


void SerializeResponse(const ServerResponse& rep, WriteBuffer& b);
ServerResponse DeserializeResponse(ReadBuffer& b);
