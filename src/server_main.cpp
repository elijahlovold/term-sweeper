#include "config_controller.h"

#include "plog/Log.h"
#include "plog/Initializers/RollingFileInitializer.h"
#include "server_controller.h"
#include "lmdb++.h"

#include <xxhash.h>
#include <getopt.h>
#include <iostream>
#include <filesystem>

#define VERSION "1.2.3"

#ifdef _WIN32
const char* home_env = std::getenv("USERPROFILE");
std::string home = home_env ? home_env : "C:\\";

const std::string default_config  = home + "\\AppData\\Roaming\\TermSweeper\\vim_sweeper.ini";
const std::string default_state   = home + "\\AppData\\Local\\TermSweeper\\";
const std::string default_server_log = default_state + "log\\server.log";
const std::string default_profile = default_state + "profiles.vterm";
#else
const char* home_env = std::getenv("HOME");
std::string home = home_env ? home_env : "~";

const std::string default_config  = home + "/.config/vim-sweeper/vim-sweeper.ini";
const std::string default_state   = home + "/.local/share/vim-sweeper/";
const std::string default_server_log = default_state + "log/server.log";
const std::string default_profile = default_state + "profiles.vterm";
#endif

int main(int argc, char** argv) {
    std::string config_path = default_config;
    bool headless {false};
    bool remote {false};
    int opt;
    while ((opt = getopt(argc, argv, "hvc:sr")) != -1) {
        switch (opt) {
            case 'h':
                std::cout << "Help: \n";
                return 0;
            case 'v':
                std::cout << "Version: " << VERSION << "\n";
                return 0;
            case 'c':
                config_path = std::string(optarg);
                std::cout << "Using config: at " << config_path << "\n";
                break;
            default:
                std::cout << "Unknown option\n";
        }
    }
    const std::string* log = &default_server_log;

    // create init directories if needed
    std::filesystem::create_directories(
        std::filesystem::path(*log).parent_path()
    );
    plog::init(plog::debug, (*log).c_str(), 1'000'000, 5);
    PLOGD << "Starting Vim Sweeper Server";

    ConfigController::EnsureConfigExists(config_path);
    ConfigController& config = ConfigController::getInstance();
    PLOGD << "Attempting config load from " << config_path;
    if (!config.load(config_path)) {
        PLOGE << "Failed to load config!";
        std::cerr << "Failed to load config file at: ";
        std::cerr << config_path << std::endl;
        return EXIT_FAILURE;
    }
    PLOGD << "Config loaded successfully";
    std::filesystem::create_directories(
        std::filesystem::path(default_profile).parent_path()
    );
    PLOGD << "Attempting profiles load from " << default_profile;
    if (false) { // TODO: load profiles
        PLOGE << "Failed to load profiles!";
        std::cerr << "Failed to load profiles file at: ";
        std::cerr << default_profile << std::endl;
        return EXIT_FAILURE;
    }
    PLOGD << "Profiles loaded successfully";

    long default_port_i = config.getLong("SERVER", "port", fb_port_i);

    long port = default_port_i;
    try {
        asio::io_context io;

        // Try to bind to the fixed server port as "lock"
        asio::ip::tcp::acceptor locked_acceptor(io);
        asio::error_code ec;
        locked_acceptor.open(asio::ip::tcp::v4(), ec);
        if (ec) {
            std::cerr << "Failed to open socket: " << ec.message() << "\n";
            return EXIT_FAILURE;
        }

        locked_acceptor.bind(asio::ip::tcp::endpoint(asio::ip::tcp::v4(), port), ec);
        if (ec) {
            std::cerr << "Another server is already running. Exiting.\n";
            return EXIT_SUCCESS;
        }

        locked_acceptor.listen(asio::socket_base::max_listen_connections, ec);
        if (ec) {
            std::cerr << "Listen failed: " << ec.message() << "\n";
            return EXIT_FAILURE;
        }

        std::cout << "Server started on port " << default_port_i << "\n";

        // Main server loop
        Server server{io, locked_acceptor};
        server.RunServer();

    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
};
