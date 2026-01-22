#pragma once

#include "iface_server.h"
#include "transport_local.h"
#include "transport_remote.h"
#include "server.h"
#include "player.h"
#include "tile.h"

#include <chrono>
#include <list>
#include <ncpp/NotCurses.hh>
#include <notcurses/notcurses.h>
#include <unordered_map>

class NCClient {
public:
    NCClient(TransportLocal& t);
    ~NCClient();

    void RunGame();
    void ThrottledRender();
    bool OpenRemote(std::string_view addr, std::string_view port);
    void CloseRemote(int i);

private:
    enum class State: uint8_t {
        INIT_SERVER,
        PLAYING,
        MENU,
        RESULTS,
        CONFIG,
        EXIT,
    };

    // server / transports
    TransportLocal& local_transport;
    // TODO: maybe unordered map would be better
    std::list<TransportRemote> remote_transports;
    TransportABC* active_transport;
    asio::io_context io;

    // notcurses
    notcurses* nc;
    unsigned rows, cols;
    ncplane* stdn;
    ncplane* minefield_layer;
    ncplane* numline_layer;

    // game objects
    bool line_left, line_right, line_top, line_bottom;
    Vec2<size_t> board_offset;
    BoardView board_view;
    PlayersView players_view; // client's player is always at [0]
    PlayerId active_player_id;
    BoardId active_board_id;
    std::unordered_map<char, Vec2<size_t>> marks;

    // render
    std::chrono::time_point<std::chrono::steady_clock> next_render;
    std::chrono::microseconds refresh_period;
    bool pending_render;

    std::optional<State> HandleServerResponse(const ServerResponse& response);
    std::optional<ncinput> GetEvents();
    State RunInit();
    State RunPlaying(ncinput ni);
    State RunMenu(ncinput ni);
    State RunConfig(ncinput ni);
    State RunResults(ncinput ni);

    bool LoadConfig(std::string config_file);
    bool LoadUsers(std::string users_file);


    inline bool ValidateCoords(size_t x, size_t y) {
        return x < cols && y < rows;
    }

    void ResetRenderPoint();

    enum SearchTarget {
        START,
        R_START,
        END,
        R_END
    };
    Vec2<size_t> FindNextUnknown(Vec2<int> search_dir, SearchTarget tar);

    // Drawing functions
    void DrawBackground();

    bool DrawTile(const TileSprite& sprite, Vec2<size_t> pos);
    void DrawBoard(const BoardView& b_view);

    bool ClearPlayer(size_t x, size_t y);
    void ClearAllPlayers();
    bool DrawPlayer(const PlayerSprite& player);
    bool DrawPlayers(const PlayersView& players);
    PlayerSprite GetPlayer();
    void DrawLineNumbers();

    void DrawMenu();

    void DrawWin();
    void DrawLose();
};
