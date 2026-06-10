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
        return ServerGeneric {
            .success = b.read<bool>()
        };
    }
};

struct ServerChunk {
    ChunkView chunk;

    void serialize(WriteBuffer& b) const {
        b.write(chunk.seed);
        b.write(chunk.tiles);
    }
    static ServerChunk deserialize(ReadBuffer& b) {
        return ServerChunk {
            .chunk = {
                .seed = b.read<BoardId>(),
                .tiles = b.read_vector2d<TileSprite>()
            }
        };
    }
};

struct ServerBoardInfo {
    Board::Info info;

    void serialize(WriteBuffer& b) const {
        b.write(info);
    }
    static ServerBoardInfo deserialize(ReadBuffer& b) {
        return ServerBoardInfo {
            .info = b.read<Board::Info>()
        };
    }

};

struct ServerPlayers {
    PlayersView players;

    void serialize(WriteBuffer& b) const {
        b.write(players);
    }
    static ServerPlayers deserialize(ReadBuffer& b) {
        return ServerPlayers {
            .players = b.read_vector<PlayerView>()
        };
    }
};

struct ServerGameEnd {
    bool won;

    void serialize(WriteBuffer& b) const {
        b.write(won);
    }
    static ServerGameEnd deserialize(ReadBuffer& b) {
        return ServerGameEnd {
            .won = b.read<bool>()
        };
    }
};

struct ServerShutdown {
    void serialize([[maybe_unused]] WriteBuffer& b) const {}
    static ServerShutdown deserialize([[maybe_unused]] ReadBuffer& b) {
        return ServerShutdown {};
    }
};

using ServerResponse = std::variant<
    ServerGeneric,
    ServerChunk,
    ServerBoardInfo,
    ServerPlayers,
    ServerGameEnd,
    ServerShutdown
>;

enum class ServerMsgType : uint8_t {
    Generic   = 0,
    Board     = 1,
    BoardInfo = 2,
    Players   = 3,
    GameEnd   = 4,
    ServerShutdown = 5,
};


void SerializeResponse(const ServerResponse& rep, WriteBuffer& b);
ServerResponse DeserializeResponse(ReadBuffer& b);
