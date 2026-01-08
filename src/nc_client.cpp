#include "nc_client.h"
#include "iface_server.h"
#include "iface_client.h"
#include "transport_abc.h"

#include "plog/Log.h"
#include <ncpp/NotCurses.hh>
#include <notcurses/notcurses.h>

#include <chrono>
#include <thread>
#include <optional>
#include <variant>

NCClient::NCClient(TransportABC& t): transport(t), active_player_id{}, active_board_id{} {
    notcurses_options opts{};
    nc = notcurses_init(&opts, nullptr);
    if(!nc) return;

    stdn = notcurses_stddim_yx(nc, &this->rows, &this->cols);

    ncplane_options fgopts{};
    fgopts.y = 0;
    fgopts.x = 0;
    fgopts.rows = rows;
    fgopts.cols = cols;

    uint64_t transparent_chan{0};
    ncchannels_set_fg_alpha(&transparent_chan, NCALPHA_TRANSPARENT);
    ncchannels_set_bg_alpha(&transparent_chan, NCALPHA_TRANSPARENT);

    minefield_layer = ncplane_create(stdn, &fgopts);
    ncplane_set_base(minefield_layer, " ", 0, transparent_chan);

    // init background gradient
    for(unsigned int y{0}; y < rows; y++) {
        for(unsigned int x{0}; x < cols; x++) {
            uint8_t r = ((float)x / cols) * 256;
            uint8_t g = ((float)y / rows) * 256;
            uint8_t b = (x + y) % 256;

            ncplane_set_bg_rgb8_clipped(stdn, r, g, b);
            ncplane_putstr_yx(stdn, y, x, " ");
        }
    }

    refresh_period = std::chrono::microseconds(16667);
    pending_render = true;
    ResetRenderPoint();

    LoadConfig("");
    LoadUsers("");
}

NCClient::~NCClient() {
    notcurses_stop(nc);
}

bool NCClient::LoadConfig([[maybe_unused]] std::string config_file) {
    return true;
};

bool NCClient::LoadUsers([[maybe_unused]] std::string users_file) {
    return false;
};

void NCClient::Run() {
    RunSetup();
    PLOGD << "Client setup done";

    // TODO: consider if a state machine is proper here
    bool playing = true;
    while (playing) {
        std::optional<ServerResponse> response = transport.recv_from_server();
        if (response) {
            playing = HandleServerResponse(*response);
        }
        GetEvents();
        ThrottledRender();
    }
}

void NCClient::RunSetup() {
    // state machine to run setup
    enum class State: uint8_t {
        GET_PLAYERS,
        GET_BOARDS,
        WAIT_BOARDS,
        SETUP_DONE,
        SETUP_FAILED,
    };
    State state{State::GET_PLAYERS};

    // TODO: add timeout
    while (state != State::SETUP_DONE && state != State::SETUP_FAILED) {
        // TODO: consider adding a blocking recieve from server
        std::optional<ServerResponse> response = transport.recv_from_server();

        // TODO: consider if HandleServerResponse is better here
        switch (state) {
            case State::GET_PLAYERS:
                transport.send_to_server(ClientGetPlayers{});
                PLOGD << "Requesting players from server";
                state = State::GET_BOARDS;
                break;
            case State::GET_BOARDS:
                if (response) {
                    if (auto* r = std::get_if<ServerPlayers>(&(*response))) {
                        players_view = std::move(r->players);
                        active_player_id = players_view[0].id;
                        PLOGD << "Player set to: " << active_player_id;
                        ClearAllPlayers();
                        DrawPlayer(players_view[0]);
                        pending_render = true;
                        if (players_view.empty()) {
                            state = State::SETUP_DONE;
                            PLOGE << "Recieved 0 players from server";
                            break;
                        }
                        transport.send_to_server(ClientGetPlayerBoards{players_view[0].id});
                        state = State::WAIT_BOARDS;
                    }
                    // TODO: handle other responses, maybe failed responses
                } else {
                    std::this_thread::sleep_for(std::chrono::milliseconds{10});
                }
                break;
            case State::WAIT_BOARDS:
                if (response) {
                    if (auto* r = std::get_if<ServerBoard>(&(*response))) {
                        board_view = std::move(r->board);
                        active_board_id = board_view.id;
                        PLOGD << "Board set to: " << active_board_id;
                        DrawBoard(board_view);
                        pending_render = true;
                    }
                    state = State::SETUP_DONE;
                } else {
                    std::this_thread::sleep_for(std::chrono::milliseconds{10});
                }
                break;
            default:
                state = State::SETUP_FAILED;
                break;
        }
    }
}

void NCClient::GetEvents() {
    static int num_prefix{1};
    static bool prefix_set{false};

    ncinput ni;
    uint32_t ev {notcurses_get_nblock(nc, &ni)};

    if(ni.evtype == NCTYPE_RELEASE || ev == 0)
        return;

    bool ev_is_num {ev >= '0' && ev <= '9'};
    if (ev_is_num) {
        int num {static_cast<int>(ev - '0')};
        if (!prefix_set && num > 0) {
            prefix_set = true;
            num_prefix = num;
        } else if (prefix_set) {
            num_prefix *= 10;
            num_prefix += num;
        }
    }

    // some events can be handled entirely on the client,
    // others, need to send to the server.
    if(ev == 'q') {
        transport.send_to_server(ClientQuit{});
    }
    if (ev == '0') {
        transport.send_to_server(ClientMovePlayer{active_player_id, {0, GetPlayer().pos.y}});
    }
    else if (ev == '4' && (ni.modifiers & NCKEY_MOD_SHIFT)) {
        transport.send_to_server(ClientMovePlayer{active_player_id, {14, GetPlayer().pos.y}});
    }
    else if (ev == 'G') {
        transport.send_to_server(ClientMovePlayer{active_player_id, {GetPlayer().pos.x, 14}});
    }
    else if (ev == 'h') {
        transport.send_to_server(ClientDeltaPlayer{active_player_id, {-num_prefix, 0}});
    }
    else if (ev == 'l') {
        transport.send_to_server(ClientDeltaPlayer{active_player_id, {num_prefix, 0}});
    }
    else if (ev == 'k') {
        transport.send_to_server(ClientDeltaPlayer{active_player_id, {0, -num_prefix}});
    }
    else if (ev == 'j') {
        transport.send_to_server(ClientDeltaPlayer{active_player_id, {0, num_prefix}});
    }
    else if (ev == 'w') {

    }
    else if (ev == 'e') {

    }
    else if (ev == 'b') {

    }
    else if (ev == 'f' || ev == ' ') {
        if (players_view.size() != 0)
        transport.send_to_server(ClientToggleFlag{active_player_id, GetPlayer().pos});
    }
    else if (ev == 'x') {
        transport.send_to_server(ClientReveal{active_player_id, GetPlayer().pos});
    }
    if (prefix_set && !(ev_is_num)) {
        num_prefix = 1;
        prefix_set = false;
    }
}

bool NCClient::HandleServerResponse(const ServerResponse& response) {
    struct Handler {
        NCClient& client;

        bool operator()([[maybe_unused]] const ServerGeneric& _) const {
            return true;
        }

        bool operator()(const ServerBoard& p) const {
            client.DrawBoard(p.board);
            client.pending_render = true;
            return true;
        }

        bool operator()(const ServerPlayers& p) const {
            if (p.players.size() == 0) {
                PLOGE << "Recieved 0 players from server!";
                return false;
            }
            client.ClearAllPlayers();
            client.DrawPlayers(p.players);
            client.pending_render = true;
            return true;
        }

        bool operator()(const ServerGameEnd& p) const {
            client.pending_render = true;
            if (p.won) {
                client.HandleWin();
                return false;
            }
            client.HandleLose();
            return false;
        }
    };
    return std::visit(Handler{*this}, response);
}

void NCClient::ThrottledRender() {
    if (pending_render) {
        notcurses_render(nc);
        pending_render = false;
    }
    std::this_thread::sleep_until(next_render);
    next_render += refresh_period;
}

void NCClient::ResetRenderPoint() {
    next_render = std::chrono::steady_clock::now();
}

bool NCClient::DrawTile(const TileSprite& sprite, size_t x, size_t y) {
    size_t x_tar{2*x + 1};
    size_t y_tar{y + 1};
    if (!ValidateCoords(x_tar, y_tar)) {
        return false;
    }
    ncplane_set_fg_rgb(minefield_layer, sprite.color);
    ncplane_putchar_yx(minefield_layer, y_tar, x_tar, sprite.symbol);
    return true;
}

void NCClient::DrawBoard(const BoardView& b_view) {
    board_view = b_view;
    for (size_t x{0}; x < board_view.tiles.size(); x++) {
        for (size_t y{0}; y < board_view.tiles[x].size(); y++) {
            DrawTile(board_view.tiles[x][y], board_view.origin.x+x, board_view.origin.y+y);
        }
    }
}

bool NCClient::ClearPlayer(size_t x, size_t y) {
    size_t max_x{2*x + 2};
    size_t tar_y{y + 1};
    if (!ValidateCoords(max_x, tar_y)) {
        return false;
    }
    ncplane_putchar_yx(minefield_layer, tar_y, 2*x, ' ');
    ncplane_putchar_yx(minefield_layer, tar_y, max_x, ' ');
    return true;
}

void NCClient::ClearAllPlayers() {
    // TODO: this is super non-optimal, shouldn't have to use the function
    for (size_t x = 0; x < cols; x += 2) {
        for (size_t y = 0; y < rows; y++) {
            ncplane_putchar_yx(minefield_layer, y, x, ' ');
            ncplane_putchar_yx(minefield_layer, y, x+2, ' ');
        }
    }
}

bool NCClient::DrawPlayer(const PlayerSprite& player) {
    size_t max_x = 2*player.pos.x + 2;
    size_t tar_y = player.pos.y + 1;
    if (!ValidateCoords(max_x, tar_y)) {
        return false;
    }
    ncplane_set_styles(minefield_layer, NCSTYLE_BOLD);
    ncplane_set_fg_rgb(minefield_layer, player.color);
    ncplane_putchar_yx(minefield_layer, tar_y, 2*player.pos.x, player.symbol_l);
    ncplane_putchar_yx(minefield_layer, tar_y, max_x, player.symbol_r);
    ncplane_set_styles(minefield_layer, NCSTYLE_NONE);
    return true;
};

bool NCClient::DrawPlayers(const PlayersView& players) {
    for (const PlayerSprite& p: players) {
        DrawPlayer(p);
    }
    players_view = players;
    return true;
}

PlayerSprite NCClient::GetPlayer() {
    if (players_view.size() == 0) {
        PLOGE << "No players";
    }
    return players_view[0];
}

void NCClient::HandleWin() {
    ncplane_set_fg_rgb(minefield_layer, 0x00ff00);
    ncplane_putstr_yx(minefield_layer, 7, 7, "YAY, you win!!!");
}

void NCClient::HandleLose() {
    ncplane_set_fg_rgb(minefield_layer, 0xff0000);
    ncplane_putstr_yx(minefield_layer, 7, 7, "YOU LOSE!!!");
}
