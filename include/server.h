#pragma once

#include "player.h"
#include "board.h"
#include "transport_abc.h"
#include "transport_local.h"
#include "transport_remote.h"
#include "utils.h"

#include <fcntl.h>
#include <list>
#include <unordered_map>
#include <vector>

// fallbacks, these should be defined: args, config, fallback
constexpr int fb_port_i {31415};
constexpr const char* fb_port_c {"31415"};
constexpr const char* fb_addr {"127.0.0.1"};

class Server {
public:
    Server() : local_running{true}{
        NewBoard();
        NewPlayer();
    }

    void RunLocal(TransportLocal& t);
    void CloseLocal() { local_running = false; }
    void RunRemote(int port);
    void AcceptNewClient();
    void StartReceive(TransportABC* t);
    bool HandleRequest(const ClientRequest&& request, TransportABC* transport);

private:
    asio::io_context io;
    std::optional<asio::ip::tcp::acceptor> acceptor;
    bool local_running;

    std::list<std::unique_ptr<TransportABC>> transports;
    std::unordered_map<BoardId, Board> boards;
    std::unordered_map<PlayerId, Player> players;
    std::unordered_map<Vec2<size_t>, std::vector<PlayerId>, Vec2Hash<size_t>> spatial_player_map;

    BoardId NewBoard();
    inline size_t GetNumBoards() { return boards.size(); }
    inline bool ValidateBoard(BoardId id) { return boards.contains(id); }

    PlayerId NewPlayer();
    inline size_t GetNumPlayers() { return players.size(); }
    bool ValidatePlayer(PlayerId id) { return players.contains(id); }
    std::optional<BoardId> GetPlayerBoard(PlayerId id) {
        if (!ValidatePlayer(id)) return {};
        Player& player {players.at(id)};
        std::optional<BoardId> board_id = player.GetActiveBoard();
        if (!board_id) return {};
        if (!ValidateBoard(*board_id)) return {};
        return board_id;
    }
    PlayersView GetPlayersView();
    PlayersView GetPlayersView(Rect v);
    bool DeltaPlayer(PlayerId id, Vec2<int> delta);
    bool MovePlayer(PlayerId id, Vec2<size_t> pos);
};
