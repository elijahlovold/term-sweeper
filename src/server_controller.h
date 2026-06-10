#pragma once

#include "player.h"
#include "board.h"
#include "transport_abc.h"
#include "transport_local.h"
#include "transport_remote.h"
#include "utils.h"

#include <fcntl.h>
#include <forward_list>
#include <unordered_map>

// fallbacks, these should be defined: args, config, fallback
constexpr int fb_port_i {31415};
constexpr const char* fb_port_c {"31415"};
constexpr const char* fb_addr {"127.0.0.1"};

class Server {
public:
    Server(asio::io_context& io, asio::ip::tcp::acceptor& locked_acceptor):
        io{io}, acceptor{locked_acceptor} {}
    ~Server() {
        Shutdown();
    }

    void RunServer();

private:
    asio::io_context& io;
    asio::ip::tcp::acceptor& acceptor;
    std::unordered_map<PlayerId, std::shared_ptr<TransportABC>> transports;

    std::unordered_map<BoardId, Board> boards;
    std::unordered_map<PlayerId, Player> players;

    void AcceptNewClient();
    void StartReceive(std::shared_ptr<TransportABC> t);
    bool HandleRequest(const ClientRequest&& request, std::shared_ptr<TransportABC> t);
    void RemoveTransport(const std::shared_ptr<TransportABC>& target);
    void Shutdown();

    BoardId NewBoard();
    inline size_t GetNumBoards() { return boards.size(); }
    inline bool ValidateBoard(BoardId id) { return boards.contains(id); }

    void NewPlayer(PlayerId id);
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
    PlayersView GetPlayersView(BoardId board_id, ChunkSeed chunk_s);
    bool MovePlayer(PlayerId id, ChunkSeed chunk_pos, Vec2<size_t> pos);
};
