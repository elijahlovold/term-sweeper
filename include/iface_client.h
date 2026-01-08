#pragma once

#include "board.h"
#include "player.h"
#include "utils.h"
#include <cstddef>
#include <string>
#include <variant>

struct ClientInit {
    // TODO: add some form of id
};

struct ClientQuit {};

struct ClientNewGame {
    PlayerId player_id;
    Vec2<size_t> size;
    size_t num_mines;
    unsigned int seed;
};

struct ClientLoad {
    PlayerId player_id;
    std::string file_name;
};

struct ClientSave {
    PlayerId player_id;
    std::string file_name;
};

struct ClientGetPlayers {};

struct ClientGetPlayerBoards {
    PlayerId player_id;
};

struct ClientSelectBoard {
    PlayerId player_id;
    BoardId board_id;
};

struct ClientGetBoard {
    PlayerId player_id;
    BoardId board_id;
    Vec2<size_t> pos;
    Vec2<size_t> size;
};

struct ClientDeltaPlayer {
    PlayerId player_id;
    Vec2<int> delta;
};

struct ClientMovePlayer {
    PlayerId player_id;
    Vec2<size_t> pos;
};

struct ClientReveal {
    PlayerId player_id;
    Vec2<size_t> pos;
};

struct ClientToggleFlag {
    PlayerId player_id;
    Vec2<size_t> pos;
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

