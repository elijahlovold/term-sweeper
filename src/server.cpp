#include "server.h"

#include "config_controller.h"
#include "iface_server.h"
#include "iface_client.h"

#include <random>
#include <variant>

void Server::RunLocal(TransportLocal& t) {
    while(local_running) {
        ClientRequest cmd = t.recv_from_client_blocking();
        HandleRequest(std::move(cmd), &t);
    }
}

void Server::RunRemote(int port) {
    acceptor = {io, asio::ip::tcp::endpoint(asio::ip::tcp::v4(), port)}, 
    AcceptNewClient();
    io.run();
}

void Server::AcceptNewClient() {
    acceptor.value().async_accept([this](asio::error_code ec, asio::ip::tcp::socket client){
        if (!ec) {
            PLOGD << "Accepted client";
            transports.push_back(std::make_unique<TransportRemote>(std::move(client)));
            StartReceive(transports.back().get());
        }
        AcceptNewClient(); // keep accepting
    });
}

void Server::StartReceive(TransportABC* t) {
    asio::post(io, [t, this]() {
        if (auto req {t->recv_from_client()}) { // non-blocking
            if (!HandleRequest(std::move(*req), t)) {
                auto it = std::find_if(transports.begin(), transports.end(),
                    [t](const auto& uptr) { return uptr.get() == t; });
                if (it != transports.end()) {
                    transports.erase(it);
                }
                PLOGD << "Disconnect client";
                return; // do NOT schedule next StartReceive
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        StartReceive(t); // schedule next read
    });
}


bool Server::HandleRequest(const ClientRequest&& request, TransportABC* transport) {
    struct Handler {
        Server& server;
        TransportABC& transport;

        void operator()([[maybe_unused]] const ClientInit& _) const {}

        void operator()([[maybe_unused]] const ClientQuit& _) const {
            transport.send_to_client(ServerGameEnd{false});
        }

        void operator()(const ClientNewGame& p) const {
            BoardId id = GenUuid64();
            server.boards.insert({id, Board{id, p.size, p.num_mines, p.seed}});
            transport.send_to_client(ServerBoard{server.boards.at(id).GetBoardView()});
        }

        void operator()([[maybe_unused]] const ClientLoad& p) const {
            // Board board = Board::FromFile(p.file_name);
            // server.boards.insert({board.GetId(), std::move(board)});
            transport.send_to_client(ServerGeneric{true});
        }

        void operator()(const ClientSave& p) const {
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) return;
            server.boards.at(*board_id).SaveFile(p.file_name);
            transport.send_to_client(ServerGeneric{true});
        }

        void operator()([[maybe_unused]] const ClientGetPlayers& _) const {
            transport.send_to_client(ServerPlayers{server.GetPlayersView()});
        }

        void operator()([[maybe_unused]] const ClientGetPlayerBoards& p) const {
            // TODO: fix
            std::vector<BoardView> board_views{};
            board_views.reserve(server.boards.size());
            for (const auto& [_, p] : server.boards) {
                board_views.push_back(p.GetBoardView());
            }
            server.players.at(p.player_id).SetActiveBoard(board_views[0].id);
            std::optional<BoardId> foo = server.players.at(p.player_id).GetActiveBoard();
            if (foo) {
                PLOGD << "Setting player " << p.player_id << " active board to: " << foo.value();
            }
            transport.send_to_client(ServerBoard{board_views[0]});
        }

        void operator()(const ClientSelectBoard& p) const {
            if (!server.ValidateBoard(p.board_id)) {
                PLOGE << "Client: " << p.player_id << " failed to set active board to " << p.board_id;
                return;
            }
            server.players.at(p.player_id).SetActiveBoard(p.board_id);
        }

        void operator()(const ClientGetBoard& p) const {
            transport.send_to_client(ServerBoard{server.boards.at(p.board_id).GetBoardView()});
        }

        void operator()(const ClientDeltaPlayer& p) const {
            if (!server.DeltaPlayer(p.player_id, p.delta)) {
                PLOGE << "Client: " << p.player_id << " failed to delta";
            }
            transport.send_to_client(ServerPlayers{server.GetPlayersView()});
        }

        void operator()(const ClientMovePlayer& p) const {
            if (!server.MovePlayer(p.player_id, p.pos)) {
                PLOGE << "Client: " << p.player_id << " failed to move";
            }
            transport.send_to_client(ServerPlayers{server.GetPlayersView()});
        }

        void operator()(const ClientReveal& p) const {
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) {
                PLOGE << "Client: " << p.player_id << " failed to reveal tile, no active board";
                return;
            }
            server.players.at(p.player_id).IncRevealed();
            Board& board = server.boards.at(*board_id);
            std::optional game_end = board.Reveal(p.pos);
            transport.send_to_client(ServerBoard{board.GetBoardView()});
            if (game_end) {
                transport.send_to_client(ServerGameEnd{*game_end});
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
            board.ToggleFlag(p.pos);
            transport.send_to_client(ServerBoard{board.GetBoardView()});
        }
    };
    PLOGD << "Recieved request from client: " << request.index();
    std::visit(Handler{*this, *transport}, request);
    return true;
}

// TODO:
BoardId Server::NewBoard() {
    BoardId id = GenUuid64();

    ConfigController& config = ConfigController::getInstance();
    size_t grid_size {static_cast<size_t>(config.getLong("SERVER/BOARD", "grid_size", 20))};
    size_t n_mines {static_cast<size_t>(config.getLong("SERVER/BOARD", "n_mines", 35))};

    boards.insert({id, Board{id, {grid_size, grid_size}, n_mines, std::random_device{}()}});
    PLOGD << "Board added: " << id;
    return id;
}

PlayerId Server::NewPlayer() {
    PlayerId id = GenUuid64();
    players.insert({id, Player{id}});
    PLOGD << "Player added: " << id;
    return id;
}

PlayersView Server::GetPlayersView() {
    PlayersView players_view;
    players_view.reserve(players.size());
    for (const auto& [_, p] : players) {
        players_view.push_back(p.GetSprite());
    }
    return players_view;
}

PlayersView Server::GetPlayersView(Rect v) {
    PlayersView players_view{};
    for (const auto& [_, p] : players) {
        Vec2<size_t> pos = p.GetPos();
        if (pos.x >= v.pos.x && pos.x < v.pos.x + v.size.x
            && pos.y >= v.pos.y && pos.y < v.pos.y + v.size.y)
        {
            players_view.push_back(p.GetSprite());
        }
    }
    return players_view;
}

bool Server::DeltaPlayer(PlayerId id, Vec2<int> delta) {
    if (!ValidatePlayer(id)) return false;
    players.at(id).DeltaPlayer(delta);
    return true;
}

bool Server::MovePlayer([[maybe_unused]] PlayerId id, [[maybe_unused]] Vec2<size_t> pos) {
    // if (!ValidatePlayer(id) || !board.ValidateCoords(pos)) return false;
    if (!ValidatePlayer(id)) return false;
    players.at(id).MovePlayer(pos);
    return true;
}
