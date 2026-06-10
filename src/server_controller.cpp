#include "server_controller.h"

#include "config_controller.h"
#include "iface_server.h"
#include "iface_client.h"

#include <random>
#include <variant>

void Server::RunServer() {
    AcceptNewClient();
    io.run();
}

void Server::AcceptNewClient() {
    acceptor.async_accept([this](asio::error_code ec, asio::ip::tcp::socket client){
        if (!ec) {
            PLOGD << "Accepted client";
            auto t = std::make_shared<TransportRemote>(std::move(client));
            StartReceive(t);
        }
        AcceptNewClient(); // keep accepting
    });
}

void Server::StartReceive(std::shared_ptr<TransportABC> t) {
    asio::post(io, [t, this]() {
        if (auto req {t->recv_from_client()}) { // non-blocking
            if (!HandleRequest(std::move(*req), t)) {
                RemoveTransport(t);
                PLOGD << "Disconnect client";
                return; // do NOT schedule next StartReceive
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        StartReceive(t); // schedule next read
    });
}

void Server::RemoveTransport(const std::shared_ptr<TransportABC>& target) {
    transports.erase(key);
}

void Server::Shutdown() {
    // TODO: close all transports first
    for (auto t : transports) {

    }
    acceptor.close();
    io.stop();
}

bool Server::HandleRequest(const ClientRequest&& request, std::shared_ptr<TransportABC> t) {
    struct Handler {
        Server& server;
        TransportABC& transport;

        void operator()(const ClientInit& p) const {
            if (!server.players.contains(p.player_id)) {
                server.NewPlayer(p.player_id);
                PLOGD << "Player added: " << p.player_id;
            }
            transport.send_to_client(ServerGeneric{true});
        }

        void operator()(const ClientQuit& p) const {
            // TODO: unset player vars, unload data
            transport.send_to_client(ServerGameEnd{false});
        }

        void operator()(const ClientNewGame& p) const {
            BoardId id = GenUuid64();
            server.boards.insert({id, Board{id, 1, p.size, p.num_mines, p.seed}});
            transport.send_to_client(ServerGeneric{true});
        }

        void operator()(const ClientLoad& p) const {
            std::optional<Board> board = Board::FromFile(p.file_name);
            if (!board) {
                transport.send_to_client(ServerGeneric{false});
                return;
            }
            BoardId id = board->GetId();
            server.boards.insert({id, std::move(*board)});
            transport.send_to_client(ServerGeneric{true});
        }

        void operator()(const ClientSave& p) const {
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) return;
            server.boards.at(*board_id).SaveFile(p.file_name);
            transport.send_to_client(ServerGeneric{true});
        }

        void operator()(const ClientGetPlayers& p) const {
            auto board_id { server.players.at(p.player_id).GetActiveBoard() };
            if (!board_id) {
                PLOGE << "Error, player has no active board!";
                return;
            }

            transport.send_to_client(
                ServerPlayers{server.GetPlayersView(*board_id, p.chunk_s)}
            );
        }

        void operator()(const ClientGetPlayerBoards& p) const {
            // TODO: fix
            std::vector<Board::Info> board_views{};
            board_views.reserve(server.boards.size());
            for (const auto& [_, p] : server.boards) {
                board_views.push_back(p.GetInfo());
            }
            server.players.at(p.player_id).SetActiveBoard(board_views[0].id);
            std::optional<BoardId> foo = server.players.at(p.player_id).GetActiveBoard();
            if (foo) {
                PLOGD << "Setting player " << p.player_id << " active board to: " << foo.value();
            }
            transport.send_to_client(ServerBoardInfo{board_views[0]});
        }

        void operator()(const ClientSelectBoard& p) const {
            if (!server.ValidateBoard(p.board_id)) {
                PLOGE << "Client: " << p.player_id << " failed to set active board to " << p.board_id;
                return;
            }
            server.players.at(p.player_id).SetActiveBoard(p.board_id);
        }

        void operator()(const ClientGetChunk& p) const {
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) {
                PLOGE << "Client: " << p.player_id << " failed to reveal tile, no active board";
                return;
            }
            server.players.at(p.player_id).IncRevealed();
            transport.send_to_client(ServerChunk{server.boards.at(*board_id).GetChunkView(p.chunk_s)});
        }

        void operator()(const ClientMovePlayer& p) const {
            if (!server.ValidatePlayer(p.player_id)) {
                PLOGE << "Client: " << p.player_id << " failed to move";
                return;
            }
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) {
                PLOGE << "Client: " << p.player_id << " failed to reveal tile, no active board";
                return;
            }
            Player player = server.players.at(p.player_id);
            ChunkSeed prev_chunk = player.GetPosition().chunk_s;
            server.players.at(p.player_id).SetPosition({p.chunk_s, p.pos});
            if (prev_chunk != p.chunk_s) {
                server.boards.at(*board_id).ClearChunkPlayer(prev_chunk, p.player_id);
                server.boards.at(*board_id).SetChunkPlayer(p.chunk_s, p.player_id);
            }

            transport.send_to_client(
                ServerPlayers{server.GetPlayersView(*board_id, p.chunk_s)}
            );
        }

        void operator()(const ClientReveal& p) const {
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) {
                PLOGE << "Client: " << p.player_id << " failed to reveal tile, no active board";
                return;
            }
            server.players.at(p.player_id).IncRevealed();
            Board& board = server.boards.at(*board_id);
            std::optional game_end = board.Reveal(p.chunk_s, p.pos);
            for (auto& t : server.transports) {
                t->send_to_client(ServerChunk{board.GetChunkView(p.chunk_s)});
                if (game_end) {
                    t->send_to_client(ServerGameEnd{*game_end});
                }
            }
        }

        void operator()(const ClientToggleFlag& p) const {
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) {
                PLOGE << "Client: " << p.player_id << " failed to toggle flag, no active board";
                return;
            }
            server.players.at(p.player_id).IncFlagged();
            Board& board = server.boards.at(*board_id);
            board.ToggleFlag(p.chunk_s, p.pos);
            for (auto& t : server.transports) {
                t->send_to_client(ServerChunk{board.GetChunkView(p.chunk_s)});
            }
        }
    };
    PLOGD << "Recieved request from client: " << request.index();
    std::visit(Handler{*this, *t}, request);
    return true;
}

// TODO:
BoardId Server::NewBoard() {
    BoardId id = GenUuid64();

    static ConfigController& config = ConfigController::getInstance();
    static size_t grid_size {static_cast<size_t>(config.getLong("SERVER/BOARD", "grid_size", 20))};
    static size_t n_mines {static_cast<size_t>(config.getLong("SERVER/BOARD", "n_mines", 35))};

    boards.insert({id, Board{id, 1, grid_size, n_mines, std::random_device{}()}});
    PLOGD << "Board added: " << id;
    return id;
}

void Server::NewPlayer(PlayerId id) {
    players.insert({id, Player{id}});
    PLOGD << "Player added: " << id;
}

PlayersView Server::GetPlayersView(BoardId board_id, ChunkSeed chunk_s) {
    auto chunk_players = boards.at(board_id).ChunkGetActivePlayers(chunk_s);
    PlayersView players_view;
    for (PlayerId p_id : chunk_players) {
        players_view.push_back(players.at(p_id).GetPlayerView());
    }
    // for (PlayerId p_id : chunk_players) {
    for (const auto& [_, p] : players) {
        players_view.push_back(p.GetPlayerView());
    }
    return players_view;
}

bool Server::MovePlayer(PlayerId id, ChunkSeed chunk_pos, Vec2<size_t> pos) {
    // if (!ValidatePlayer(id) || !board.ValidateCoords(pos)) return false;
    if (!ValidatePlayer(id)) return false;
    players.at(id).SetPosition({chunk_pos, pos});
    return true;
}
