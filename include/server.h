#pragma once

#include "player.h"
#include "board.h"
#include "transport_abc.h"
#include "utils.h"

#include <fcntl.h>
#include <thread>
#include <unordered_map>
#include <vector>

constexpr int player_cell_size = 100;

class Server {
public:
    Server(TransportABC &t)
        : transport(t), running(true) 
    {
        NewBoard();
        NewPlayer();
    }

    static std::thread CreateServer(TransportABC& transport) {
        return std::thread{[&transport] {
            Server server{transport};
            server.Run();
        }};
    }
    void Run();

private:
    TransportABC& transport;
    bool running;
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

    void SendResponse(ServerResponse&& response) {
        transport.send_to_client(std::move(response));
    }
};
