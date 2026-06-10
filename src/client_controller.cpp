#include "client_controller.h"

#include "config_controller.h"
#include "iface_server.h"
#include "iface_client.h"
#include "transport_abc.h"
#include "transport_local.h"
#include "transport_remote.h"

#include "plog/Log.h"
#include <cstdlib>
#include <ncpp/NotCurses.hh>

#include <chrono>
#include <notcurses/notcurses.h>
#include <stdexcept>
#include <thread>
#include <optional>
#include <variant>

using namespace ncpp;

#define INPUT_LOCATION 30, 20
#define VICTORY_LOCATION 4, 14

NCClient::NCClient(): 
    active_transport{nullptr},
    active_player_id{}, active_board_id{},
    nc({}), stdn(nc.get_stdplane(&rows, &cols)),
    mine_plane(
    stdn, {
        .y = NCALIGN_TOP,
        .x = NCALIGN_LEFT,
        .rows = rows, // TODO: figure out how large this plane should be
        .cols = cols, // TODO: figure out how large this plane should be
        .userptr = nullptr,
        .name = "minefield",
        .resizecb = ncplane_resize_realign,
        .flags = NCPLANE_OPTION_HORALIGNED,
        .margin_b = 0,
        .margin_r = 0,
    }),
    nl_plane(
    stdn, {
        .y = NCALIGN_TOP,
        .x = NCALIGN_LEFT,
        .rows = rows, // TODO: figure out how large this plane should be
        .cols = cols, // TODO: figure out how large this plane should be
        .userptr = nullptr,
        .name = "newline",
        .resizecb = ncplane_resize_realign,
        .flags = NCPLANE_OPTION_HORALIGNED,
        .margin_b = 0,
        .margin_r = 0,
    })
{
    ConfigController& config = ConfigController::getInstance();
    line_left = config.getBool("CLIENT/NC", "line_number_left", false);
    line_right = config.getBool("CLIENT/NC", "line_number_right", false);
    line_top = config.getBool("CLIENT/NC", "line_number_top", false);
    line_bottom = config.getBool("CLIENT/NC", "line_number_bottom", false);

    DrawBackground();

    uint64_t transparent_chan{0};
    ncchannels_set_fg_alpha(&transparent_chan, NCALPHA_TRANSPARENT);
    ncchannels_set_bg_alpha(&transparent_chan, NCALPHA_TRANSPARENT);

    mine_plane.set_base(" ", 0, transparent_chan);
    nl_plane.set_base(" ", 0, transparent_chan);

    ncplane_move_above(mine_plane, nl_plane);

    DrawLineNumbers();
    refresh_period = std::chrono::microseconds(16667);
    ResetRenderPoint();

    LoadUsers("");
}

NCClient::~NCClient() {
    nc.stop();
}

bool NCClient::LoadUsers([[maybe_unused]] std::string users_file) {
    return false;
}

bool NCClient::OpenRemote(std::string_view addr, std::string_view port) {
    asio::ip::tcp::socket socket(io);
    asio::ip::tcp::resolver resolver(io);
    auto endpoints = resolver.resolve(addr, port);

    asio::error_code ec;
    asio::connect(socket, endpoints, ec);
    if (!ec) {
        transports.emplace_back(std::move(socket));
        active_transport = &transports.back();
    }
    return !ec;
}

void NCClient::CloseRemote(int i) {
    // remote_transports.front();
    PLOGD << i;
    transports.erase(transports.end());
}

void NCClient::RunClient() {
    State state {State::INIT_SERVER};
    while (state != State::EXIT) {
        std::optional<ServerResponse> response = active_transport->recv_from_server();
        if (response) {
            auto req_next_state = HandleServerResponse(response.value());
            // Handle async state transitions
            if (req_next_state) {
                state = req_next_state.value();
            }
        }
        std::optional<ncinput> ni = GetEvents();

        switch (state) {
            case State::INIT_SERVER:
                state = RunInit();
                break;
            case State::PLAYING:
                if (ni) state = RunPlaying(ni.value());
                break;
            case State::MENU:
                if (ni) state = RunMenu(ni.value());
                break;
            case State::CONFIG:
                if (ni) state = RunConfig(ni.value());
                break;
            case State::RESULTS:
                if (ni) state = RunResults(ni.value());
                break;
            default:
                break;
        }
        ThrottledRender();
    }
}

NCClient::State NCClient::RunInit() {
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
        std::optional<ServerResponse> response = active_transport->recv_from_server();

        // TODO: consider if HandleServerResponse is better here
        switch (state) {
            case State::GET_PLAYERS:
                active_transport->send_to_server(ClientGetPlayers{});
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
                        DrawLineNumbers();
                        pending_render = true;
                        if (players_view.empty()) {
                            state = State::SETUP_DONE;
                            PLOGE << "Recieved 0 players from server";
                            break;
                        }
                        active_transport->send_to_server(ClientGetPlayerBoards{players_view[0].id});
                        state = State::WAIT_BOARDS;
                    }
                    // TODO: handle other responses, maybe failed responses
                } else {
                    std::this_thread::sleep_for(std::chrono::milliseconds{10});
                }
                break;
            case State::WAIT_BOARDS:
                if (response) {
                    if (auto* r = std::get_if<ServerChunk>(&(*response))) {
                        ChunkSeed seed = r->chunk.seed;
                        chunk_views[seed] = r->chunk;
                        active_board_id = seed;
                        PLOGD << "Board set to: " << active_board_id;
                        DrawBoard();
                        pending_render = true;
                    }
                    DrawLineNumbers();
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
    PLOGD << "Client setup done";
    return NCClient::State::PLAYING;
}

std::optional<ncinput> NCClient::GetEvents() {
    ncinput ni;
    notcurses_get_nblock(nc, &ni);

    if (ni.id == NCKEY_RESIZE) {
        // unsigned int new_rows, new_cols;
        // NotCurses::get_instance().refresh(&new_rows, &new_cols);
        // if (new_rows != rows || new_cols != cols) {
        //     rows = new_rows;
        //     cols = new_cols;
        //     PLOGD << "Terminal size changed - rows=" << rows << ", cols=" << cols;
        //     DrawBackground();
        // }
    }
    if (ni.evtype == NCTYPE_RELEASE || ni.id == 0) return {};
    return ni;
}

NCClient::State NCClient::RunPlaying(ncinput ni) {
    uint32_t ev {ni.eff_text[0]};

    static int num_prefix{1};
    static bool prefix_set{false};
    static char prev_char{ '\0'};
    static std::string string_input{""};

    if (!string_input.empty() or (ev == ':')) {
        // TODO: add block char - \u2588
        if (ev == NCKEY_ENTER || ev == NCKEY_ESC) {
            PLOGD << "recieved string: " << string_input;
            string_input = "";
        } else if (ev == NCKEY_BACKSPACE) {
            if (string_input.size() > 1) {
                string_input.pop_back();
            }
        } else if (ev > 0xFF) {
            return State::PLAYING;
        } else if (ni.id == 'U' && ncinput_ctrl_p(&ni)) {
            string_input = ":";
        } else {
            string_input.push_back(ev);
        }
        DrawStrInput(string_input);
        pending_render = true;
        return State::PLAYING;
    };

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
    if (ev == 'q') {
        active_transport->send_to_server(ClientQuit{});
    } else if (!prefix_set && ev == '0') {
        active_transport->send_to_server(
            ClientMovePlayer{ active_player_id, GetPlayer().pos.chunk_s,
                {0, GetPlayer().pos.chunk_pos.x }
            });
    }
    else if (ev == '$') {
        active_transport->send_to_server(
            ClientMovePlayer{ active_player_id, GetPlayer().pos.chunk_s,
                {board_view.GetBounds().x, GetPlayer().pos.chunk_pos.y}
            });
    }
    else if (prev_char == 'g' && ev == 'g') {
        active_transport->send_to_server(
            ClientMovePlayer{active_player_id, {GetPlayer().pos.x, 0}
        });
        prev_char = '\0';
    }
    else if (ev == 'G') {
        ChunkSeed chunk_s = GetPlayer().pos.chunk_s;
        active_transport->send_to_server(
            ClientMovePlayer{active_player_id, chunk_s,
            {GetPlayer().pos.chunk_pos.x, GetChunk(chunk_s).GetSize()}});
    }
    else if (prev_char == 't' && ev == 'h') {
        line_left = !line_left;
        DrawLineNumbers();
    }
    else if (prev_char == 't' && ev == 'l') {
        line_right = !line_right;
        DrawLineNumbers();
    }
    else if (prev_char == 't' && ev == 'j') {
        line_bottom = !line_bottom;
        DrawLineNumbers();
    }
    else if (prev_char == 't' && ev == 'k') {
        line_top = !line_top;
        DrawLineNumbers();
    }
    else if (prev_char == 't' && ev == 'j') {
        line_bottom = !line_bottom;
        DrawLineNumbers();
    }
    else if (ev == 'h' || ev == NCKEY_LEFT) {
        if (static_cast<long long>(GetPlayer().pos.x) - num_prefix < static_cast<long long>(board_view.origin.x)) {
            active_transport->send_to_server(ClientMovePlayer{active_player_id, {0, GetPlayer().pos.y}});
        } else {
            active_transport->send_to_server(ClientDeltaPlayer{active_player_id, {-num_prefix, 0}});
        }
    }
    else if (ev == 'l' || ev == NCKEY_RIGHT) {
        if (GetPlayer().pos.x + num_prefix > board_view.GetBounds().x) {
            active_transport->send_to_server(ClientMovePlayer{active_player_id, {board_view.GetBounds().x, GetPlayer().pos.y}});
        } else {
            active_transport->send_to_server(ClientDeltaPlayer{active_player_id, {num_prefix, 0}});
        }
    }
    else if (ev == 'k' || ev == NCKEY_UP) {
        if (static_cast<long long>(GetPlayer().pos.y) - num_prefix < static_cast<long long>(board_view.origin.y)) {
            active_transport->send_to_server(ClientMovePlayer{active_player_id, {GetPlayer().pos.x, 0}});
        } else {
            active_transport->send_to_server(ClientDeltaPlayer{active_player_id, {0, -num_prefix}});
        }
    }
    else if (ev == 'j' || ev == NCKEY_DOWN) {
        if (GetPlayer().pos.y + num_prefix > board_view.GetBounds().y) {
            active_transport->send_to_server(ClientMovePlayer{active_player_id, {GetPlayer().pos.x, board_view.GetBounds().y}});
        } else {
            active_transport->send_to_server(ClientDeltaPlayer{active_player_id, {0, num_prefix}});
        }
    }
    else if (ev == 'w') {
        Vec2<size_t> new_pos = FindNextUnknown({1,0}, SearchTarget::START);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (ev == 'W') {
        Vec2<size_t> new_pos = FindNextUnknown({0,1}, SearchTarget::START);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (ev == 'e') {
        Vec2<size_t> new_pos = FindNextUnknown({1,0}, SearchTarget::END);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (ev == 'E') {
        Vec2<size_t> new_pos = FindNextUnknown({0,1}, SearchTarget::END);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (prev_char == 'g' && ev == 'e') {
        Vec2<size_t> new_pos = FindNextUnknown({-1,0}, SearchTarget::R_END);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (prev_char == 'g' && ev == 'E') {
        Vec2<size_t> new_pos = FindNextUnknown({0,-1}, SearchTarget::R_END);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (ev == 'b') {
        Vec2<size_t> new_pos = FindNextUnknown({-1,0}, SearchTarget::R_START);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (ev == 'B') {
        Vec2<size_t> new_pos = FindNextUnknown({0,-1}, SearchTarget::R_START);
        active_transport->send_to_server(ClientMovePlayer{active_player_id, new_pos});
    }
    else if (ev == 'f' || ev == ' ') {
        if (players_view.size() != 0)
        active_transport->send_to_server(ClientToggleFlag{active_player_id, GetPlayer().pos});
    }
    else if (ev == 'x') {
        active_transport->send_to_server(ClientReveal{active_player_id, GetPlayer().pos});
    }
    if (prefix_set && !(ev_is_num)) {
        num_prefix = 1;
        prefix_set = false;
    }
    prev_char = ev;

    if (ev == 'i') {
        return State::MENU;
    }

    return State::PLAYING;
}

NCClient::State NCClient::RunMenu(ncinput ni) {
    uint32_t ev {ni.id};

    if (ev == 's') {
        return State::PLAYING;
    }


    return State::MENU;
}

NCClient::State NCClient::RunConfig(ncinput ni) {
    uint32_t ev {ni.id};

    if (ev == 'i') {
        return State::MENU;
    }

    return State::CONFIG;
}

NCClient::State NCClient::RunResults(ncinput ni) {
    uint32_t ev {ni.id};

    if (ev == 'i') {
        return State::MENU;
    }

    return State::RESULTS;
}

Vec2<size_t> NCClient::FindNextUnknown(Vec2<int> search_dir, SearchTarget tar) {
    if (search_dir.x != 0 && search_dir.y != 0) {
        PLOGE << "Cannot find next along diagonal";
        return {};
    }
    Vec2<long long> new_pos = GetPlayer().pos;

    const Vec2<long long> origin {static_cast<Vec2<long long>>(board_view.origin)};
    const Vec2<long long> bounds {static_cast<Vec2<long long>>(board_view.GetBounds())};
    const Vec2<long long> board_size {static_cast<Vec2<long long>>(board_view.GetSize())};
    if ((tar == SearchTarget::R_END || tar == SearchTarget::R_START 
            ? new_pos == origin : new_pos == bounds)) {
        return {new_pos};
    }
    Vec2<long long> prev_new_pos {new_pos};

    auto is_hidden = [&]() {
        return board_view.GetTile(new_pos).value().sprite 
            == static_cast<char>(Sprite::HIDDEN);
    };

    bool tar_hidden {tar == SearchTarget::START || tar == SearchTarget::R_END};
    bool first_block_escaped {!is_hidden() && tar_hidden};
    bool in_target_block {false};

    const int max_search_iter {9999};
    for (int i {0}; i < max_search_iter; ++i) {
        if (tar_hidden) {
            if (!first_block_escaped) {
                first_block_escaped = !is_hidden();
            } else if (is_hidden()) {
                return new_pos;
            }
        }
        else {
            if (!first_block_escaped) {
                first_block_escaped = true;
            } else if (is_hidden()) {
                in_target_block = true;
            } else if (in_target_block) {
                return prev_new_pos;
            }
        }

        prev_new_pos = new_pos;

        // inc, bounds check + wrap
        new_pos += search_dir;
        if (new_pos.x > bounds.x) {
            new_pos.x -= board_size.x;
            new_pos.y++;
        } else if (new_pos.x < origin.x) {
            new_pos.x += board_size.x;
            new_pos.y--;
        } else if (new_pos.y > bounds.y) {
            new_pos.y -= board_size.y;
            new_pos.x++;
        } else if (new_pos.y < origin.y) {
            new_pos.y += board_size.y;
            new_pos.x--;
        }

        if (new_pos == origin || new_pos == bounds) {
            return new_pos;
        }
    }
    return {};
}

std::optional<NCClient::State> NCClient::HandleServerResponse(const ServerResponse& response) {
    struct Handler {
        NCClient& client;

        std::optional<State> operator()([[maybe_unused]] const ServerGeneric& _) const {
            return {};
        }

        std::optional<State> operator()(const ServerChunk& p) const {
            client.DrawBoard(p.board);
            client.pending_render = true;
            return {};
        }

        std::optional<State> operator()(const ServerPlayers& p) const {
            if (p.players.size() == 0) {
                PLOGE << "Recieved 0 players from server!";
            }
            client.ClearAllPlayers();
            client.DrawPlayers(p.players);
            client.DrawLineNumbers();
            client.pending_render = true;
            return {};
        }

        std::optional<State> operator()(const ServerGameEnd& p) const {
            client.pending_render = true;
            if (p.won) {
                client.DrawWin();
            } else {
                client.DrawLose();
            }
            return State::RESULTS;
        }
    };
    PLOGD << "Recieved response from server: " << response.index();
    return std::visit(Handler{*this}, response);
}

void NCClient::ThrottledRender() {
    if (pending_render) {
        nc.render();
        pending_render = false;
    }
    std::this_thread::sleep_until(next_render);
    next_render += refresh_period;
}

void NCClient::ResetRenderPoint() {
    next_render = std::chrono::steady_clock::now();
}

void NCClient::DrawBackground() {
    // init background gradient
    for(unsigned int y{0}; y < rows; ++y) {
        for(unsigned int x{0}; x < cols; ++x) {
            uint8_t r = ((float)x / cols) * 256;
            uint8_t g = ((float)y / rows) * 256;
            uint8_t b = (x + y) % 256;

            stdn->set_bg_rgb8(r, g, b);
            stdn->putc(y, x, ' ');
        }
    }
    pending_render = true;
}

bool NCClient::DrawTile(const TileSprite& sprite, Vec2<size_t> pos) {
    size_t x_tar{2*pos.x + 1};
    size_t y_tar{pos.y + 1};
    if (!ValidateCoords(x_tar, y_tar)) {
        return false;
    }
    mine_plane.set_fg_rgb(sprite.color);
    if (sprite.sprite == '*') {
        mine_plane.putstr(y_tar, x_tar, "󰷚");;
    } else if (sprite.sprite == 'F') {
        mine_plane.putstr(y_tar, x_tar, "");
    } else if (sprite.sprite == '#') {

        // Extract components
        uint8_t r_fg = (sprite.color >> 16) & 0xFF;
        uint8_t g_fg = (sprite.color >> 8) & 0xFF;
        uint8_t b_fg = sprite.color & 0xFF;

        uint8_t r_bg = ((float)x_tar / cols) * 256;
        uint8_t g_bg = ((float)y_tar / rows) * 256;
        uint8_t b_bg = (x_tar + y_tar) % 256;

        // Blend (50% fg / 50% bg)
        uint8_t r = (r_fg + r_bg) >> 1;
        uint8_t g = (g_fg + g_bg) >> 1;
        uint8_t b = (b_fg + b_bg) >> 1;

        mine_plane.set_fg_rgb8(r, g, b);
        mine_plane.putstr(y_tar, x_tar, "");
    }
    else {
        if (sprite.sprite >= '1' && sprite.sprite <= '9') {
            mine_plane.styles_set(CellStyle::Bold);
        }
        mine_plane.putc(y_tar, x_tar, sprite.sprite);
        mine_plane.styles_set(CellStyle::None);
    }
    return true;
}

void NCClient::DrawBoard(const ChunkBoard& c_view) {
    board_view = c_view;
    for (size_t x{0}; x < board_view.tiles.size(); ++x) {
        for (size_t y{0}; y < board_view.tiles[x].size(); ++y) {
            DrawTile(board_view.tiles[x][y], board_offset + board_view.origin + Vec2<size_t>{x, y});
        }
    }
}

bool NCClient::ClearPlayer(size_t x, size_t y) {
    size_t max_x{2*x + 2};
    size_t tar_y{y + 1};
    if (!ValidateCoords(max_x, tar_y)) {
        return false;
    }
    mine_plane.putc(tar_y, 2*x, ' ');
    mine_plane.putc(tar_y, max_x, ' ');
    return true;
}

void NCClient::ClearAllPlayers() {
    // TODO: this is super non-optimal, shouldn't have to use the function
    for (size_t x{0}; x < cols; x += 2) {
        for (size_t y{0}; y < rows; ++y) {
            mine_plane.putc(y, x, ' ');
            mine_plane.putc(y, x+2, ' ');
        }
    }
}

bool NCClient::DrawPlayer(const PlayerSprite& player) {
    Vec2<size_t> pos_adj = board_offset + player.pos;
    size_t max_x = 2*pos_adj.x + 2;
    size_t tar_y = pos_adj.y + 1;
    if (!ValidateCoords(max_x, tar_y)) {
        return false;
    }
    ncplane_set_styles(mine_plane, NCSTYLE_BOLD);
    ncplane_set_fg_rgb(mine_plane, player.color);
    mine_plane.putc(tar_y, 2*pos_adj.x, player.symbol_l);
    mine_plane.putc(tar_y, max_x, player.symbol_r);
    ncplane_set_styles(mine_plane, NCSTYLE_NONE);
    return true;
};

bool NCClient::DrawPlayers(const PlayersView& players) {
    for (const PlayerSprite& p: players) {
        DrawPlayer(p);
    }
    players_view = players;
    return true;
}

PlayerView NCClient::GetPlayer() {
    if (players_view.size() == 0) {
        PLOGE << "No players available!";
        throw std::runtime_error("No players available!");
    }
    return players_view[0];
}

void NCClient::DrawLineNumbers() {
    //nl_plane.erase();
    // TODO: figure out clearing
    if (line_left) {
        for (size_t y{0}; y < board_view.GetSize().y; ++y) {
            size_t delta = std::abs(static_cast<int>(y) - static_cast<int>(GetPlayer().pos.y));
            if (delta == 0) {
                std::string num_str = std::to_string(y) + "|";
                mine_plane.styles_set(CellStyle::Bold);
                ncplane_putstr_yx(mine_plane, board_offset.y + y + 1, 2*board_offset.x - num_str.size(), num_str.c_str());
                mine_plane.styles_set(CellStyle::None);
            } else {
                std::string num_str = std::to_string(delta) + "|";
                ncplane_putstr_yx(mine_plane, board_offset.y + y + 1, 2*board_offset.x - num_str.size(), num_str.c_str());
            }
        }
    }
    if (line_right) {
        for (size_t y{0}; y < board_view.GetSize().y; ++y) {
            size_t delta = std::abs(static_cast<int>(y) - static_cast<int>(GetPlayer().pos.y));
            if (delta == 0) {
                std::string num_str = "|" + std::to_string(y);
                mine_plane.styles_set(CellStyle::Bold);
                ncplane_putstr_yx(mine_plane, board_offset.y + y + 1, 2*(board_offset.x + board_view.GetSize().x) + 1, num_str.c_str());
                mine_plane.styles_set(CellStyle::None);
            } else {
                std::string num_str = "|" + std::to_string(delta);
                ncplane_putstr_yx(mine_plane, board_offset.y + y + 1, 2*(board_offset.x + board_view.GetSize().x) + 1, num_str.c_str());
            }
        }
    }
    if (line_top) {
        for (size_t x{0}; x < board_view.GetSize().x; ++x) {
            size_t delta = std::abs(static_cast<int>(x) - static_cast<int>(GetPlayer().pos.x));
            if (delta == 0) {
                std::string num_str = std::to_string(x);
                mine_plane.styles_set(CellStyle::Bold);
                ncplane_putstr_yx(mine_plane, board_offset.y, 2*(board_offset.x + x) + 1, "--");
                size_t str_size{num_str.size()};
                for (size_t i{0}; i < str_size; ++i) {
                    mine_plane.putc(board_offset.y - str_size + i, 2*(board_offset.x + x) + 1, num_str.at(i));
                }
                mine_plane.styles_set(CellStyle::None);
            } else {
                std::string num_str = std::to_string(delta);
                ncplane_putstr_yx(mine_plane, board_offset.y, 2*(board_offset.x + x) + 1, "--");
                size_t str_size{num_str.size()};
                for (size_t i{0}; i < str_size; ++i) {
                    mine_plane.putc(board_offset.y - str_size + i, 2*(board_offset.x + x) + 1, num_str.at(i));
                }
            }
        }
    }
    if (line_bottom) {
        for (size_t x{0}; x < board_view.GetSize().x; ++x) {
            size_t delta = std::abs(static_cast<int>(x) - static_cast<int>(GetPlayer().pos.x));
            if (delta == 0) {
                std::string num_str = std::to_string(x);
                mine_plane.styles_set(CellStyle::Bold);
                mine_plane.putstr(board_offset.y + board_view.GetSize().y + 1, 2*(board_offset.x + x) + 1, "--");
                size_t str_size{num_str.size()};
                for (size_t i{0}; i < str_size; ++i) {
                    mine_plane.putc(board_offset.y + board_view.GetSize().y + i + 2, 2*(board_offset.x + x) + 1, num_str.at(i));
                }
                mine_plane.styles_set(CellStyle::None);
            } else {
                std::string num_str = std::to_string(delta);
                mine_plane.putstr(board_offset.y + board_view.GetSize().y + 1, 2*(board_offset.x + x) + 1, "--");
                size_t str_size{num_str.size()};
                for (size_t i{0}; i < str_size; ++i) {
                    mine_plane.putc(board_offset.y + board_view.GetSize().y + i + 2, 2*(board_offset.x + x) + 1, num_str.at(i));
                }
            }
        }
    }
    pending_render = true;
}

void NCClient::DrawStrInput(const std::string str) {
    static size_t prev_size{str.size()};
    mine_plane.set_fg_rgb(0xcccccc);
    if (str.size() < prev_size) {
        mine_plane.putstr(INPUT_LOCATION, std::string(prev_size, ' ').c_str());
    }
    mine_plane.putstr(INPUT_LOCATION, str.c_str());
    prev_size = str.size();
}

void NCClient::DrawWin() {
    mine_plane.set_fg_rgb(0x00ff00);
    mine_plane.putstr(VICTORY_LOCATION, "YAY, you win!!!");
}

void NCClient::DrawLose() {
    mine_plane.set_fg_rgb(0xff0000);
    mine_plane.putstr(VICTORY_LOCATION, "YOU LOSE!!!");
}
