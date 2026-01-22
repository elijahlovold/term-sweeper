#include "nc_client.h"
#include "config_controller.h"

#include "plog/Log.h"
#include "plog/Initializers/RollingFileInitializer.h"
#include "server.h"
#include "lmdb++.h"

#include <cstring>
#include <iostream>
#include <filesystem>
#include <thread>

#ifdef _WIN32
const char* home_env = std::getenv("USERPROFILE");
std::string home = home_env ? home_env : "C:\\";

const std::string default_config  = home + "\\AppData\\Roaming\\TermSweeper\\term_sweeper.ini";
const std::string default_state   = home + "\\AppData\\Local\\TermSweeper\\";
const std::string default_log     = default_state + "log\\debug.log";
const std::string default_profile = default_state + "profiles.term";
#else
const char* home_env = std::getenv("HOME");
std::string home = home_env ? home_env : "~";

const std::string default_config  = home + "/.config/term-sweeper/term-sweeper.ini";
const std::string default_state   = home + "/.local/share/term-sweeper/";
const std::string default_client_log     = default_state + "log/client.log";
const std::string default_server_log     = default_state + "log/server.log";
const std::string default_profile = default_state + "profiles.term";
#endif

int main(int argc, char** argv) {
    bool headless {argc > 1 && (strcmp(argv[1], "--headless") == 0)}; 
    const std::string* log = headless ? &default_server_log : &default_client_log;

    // create init directories if needed
    std::filesystem::create_directories(
        std::filesystem::path(*log).parent_path()
    );
    plog::init(plog::debug, (*log).c_str(), 1'000'000, 5);
    PLOGD << "Starting Term Sweeper";

    ConfigController& config = ConfigController::getInstance();
    PLOGD << "Attempting config load from " << default_config;
    if (!config.load(default_config)) {
        PLOGE << "Failed to load config!";
        std::cerr << "Failed to load config file at: ";
        std::cerr << default_config << std::endl;
        return 1;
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
        return 1;
    }
    PLOGD << "Profiles loaded successfully";

    long default_port_i = config.getLong("SERVER", "port", fb_port_i);
    if (headless) {
        PLOGD << "Running server headless";
        Server server{};
        server.RunRemote(default_port_i);
    } else {
        Server server{};

        // TODO: change to jthread...
        TransportLocal t{};
        std::jthread server_thread{[&server, &t] {
            server.RunLocal(t);
        }};

        NCClient nc{t};
        if (argc > 1 && (strcmp(argv[1], "--remote") == 0)) {
            PLOGD << "Connecting to remote...";
            const char* default_addr = config.get("CLIENT/TARGET", "address", fb_addr);
            const char* default_port_c = config.get("SERVER", "port", fb_port_c);
            PLOGD << (nc.OpenRemote(default_addr, default_port_c) ? "Success" : "Failed");
        }
        nc.RunGame();

        server.CloseLocal();
    }

    return 0;
};
