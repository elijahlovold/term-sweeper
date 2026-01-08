#pragma once

#include "player.h"
#include "board.h"

#include <cstdint>
#include <variant>
#include <cstring>

template<typename T>
void write_buffer(std::vector<uint8_t>& buffer, const T& v) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&v);
    buffer.insert(buffer.end(), p, p + sizeof(T));
}

template<typename T>
T read_buffer(const uint8_t*& p) {
    T v;
    std::memcpy(&v, p, sizeof(T));
    p += sizeof(T);
    return v;
}

struct ServerGeneric {
    bool success;
};

struct ServerBoard {
    BoardView board;
};

struct ServerPlayers {
    PlayersView players;
};

struct ServerGameEnd {
    bool won;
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
