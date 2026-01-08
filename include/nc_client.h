#pragma once

#include "iface_server.h"
#include "transport_abc.h"
#include "player.h"
#include "tile.h"

#include <chrono>
#include <ncpp/NotCurses.hh>
#include <notcurses/notcurses.h>

class NCClient {
public:
    NCClient(TransportABC& t);
    ~NCClient();

    void Run();
    void GetEvents();
    bool HandleServerResponse(const ServerResponse& response);
    void ThrottledRender();

private:
    TransportABC& transport;
    notcurses* nc;
    ncplane* stdn;
    unsigned rows, cols;

    BoardView board_view;
    PlayersView players_view; // client's player is always at [0]
    PlayerId active_player_id;
    BoardId active_board_id;

    std::chrono::time_point<std::chrono::steady_clock> next_render;
    std::chrono::microseconds refresh_period;
    bool pending_render;

    ncplane* minefield_layer;

    bool LoadConfig(std::string config_file);
    bool LoadUsers(std::string users_file);

    inline bool ValidateCoords(size_t x, size_t y) {
        return x < cols && y < rows;
    }

    void ResetRenderPoint();

    void RunSetup();

    bool DrawTile(const TileSprite& sprite, size_t x, size_t y);
    void DrawBoard(const BoardView& b_view);

    bool ClearPlayer(size_t x, size_t y);
    void ClearAllPlayers();
    bool DrawPlayer(const PlayerSprite& player);
    bool DrawPlayers(const PlayersView& players);
    PlayerSprite GetPlayer();

    void HandleWin();
    void HandleLose();
};
