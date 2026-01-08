#include "server.h"

#include "iface_server.h"
#include "iface_client.h"

#include "plog/Log.h"

#include <random>
#include <variant>

void Server::Run() {
    struct Handler {
        Server& server;

        void operator()([[maybe_unused]] const ClientInit& _) const {}

        void operator()([[maybe_unused]] const ClientQuit& _) const {
            server.running = false;
            server.SendResponse(ServerGameEnd{false});
        }

        void operator()(const ClientNewGame& p) const {
            BoardId id = GenUuid64();
            server.boards.insert({id, Board{id, p.size, p.num_mines, p.seed}});
            server.SendResponse(ServerBoard{server.boards.at(id).GetBoardView()});
        }

        void operator()([[maybe_unused]] const ClientLoad& p) const {
            // Board board = Board::FromFile(p.file_name);
            // server.boards.insert({board.GetId(), std::move(board)});
            server.SendResponse(ServerGeneric{true});
        }

        void operator()(const ClientSave& p) const {
            std::optional<BoardId> board_id = server.GetPlayerBoard(p.player_id);
            if (!board_id) return;
            server.boards.at(*board_id).SaveFile(p.file_name);
            server.SendResponse(ServerGeneric{true});
        }

        void operator()([[maybe_unused]] const ClientGetPlayers& _) const {
            server.SendResponse(ServerPlayers{server.GetPlayersView()});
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
            server.SendResponse(ServerBoard{board_views[0]});
        }

        void operator()(const ClientSelectBoard& p) const {
            if (!server.ValidateBoard(p.board_id)) {
                PLOGE << "Client: " << p.player_id << " failed to set active board to " << p.board_id;
                return;
            }
            server.players.at(p.player_id).SetActiveBoard(p.board_id);
        }

        void operator()(const ClientGetBoard& p) const {
            server.SendResponse(ServerBoard{server.boards.at(p.board_id).GetBoardView()});
        }

        void operator()(const ClientDeltaPlayer& p) const {
            if (!server.DeltaPlayer(p.player_id, p.delta)) {
                PLOGE << "Client: " << p.player_id << " failed to delta";
            }
            server.SendResponse(ServerPlayers{server.GetPlayersView()});
        }

        void operator()(const ClientMovePlayer& p) const {
            if (!server.MovePlayer(p.player_id, p.pos)) {
                PLOGE << "Client: " << p.player_id << " failed to move";
            }
            server.SendResponse(ServerPlayers{server.GetPlayersView()});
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
            if (game_end) {
                server.SendResponse(ServerGameEnd{*game_end});
            }
            server.SendResponse(ServerBoard{board.GetBoardView()});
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
            server.SendResponse(ServerBoard{board.GetBoardView()});
        }
    };
    while(running) {
        ClientRequest cmd = transport.recv_from_client_blocking();
        std::visit(Handler{*this}, cmd);
    }
}

// TODO:
BoardId Server::NewBoard() {
    BoardId id = GenUuid64();
    boards.insert({id, Board{id, {20, 20}, 15, std::random_device{}()}});
    return id;
}

// BoardView Server::GetBoardView(BoardId id) {
//     return boards[id].GetBoard();
// }
//
// BoardView Server::GetBoardView(BoardId id, Rect v) {
//     return boards[id].GetBoard(v);
// }

PlayerId Server::NewPlayer() {
    PlayerId id = GenUuid64();
    players.insert({id, Player{id}});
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
    // players.at(id).MovePlayer(pos);
    // return true;
    return true;
}
