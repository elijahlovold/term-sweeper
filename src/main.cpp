#include "server.h"
#include "nc_client.h"
#include "transport_local.h"
#include "transport_remote.h"
#include "config_controller.h"

#include "plog/Log.h"
#include "plog/Initializers/RollingFileInitializer.h"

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

const std::string default_config  = home + "/.config/term_sweeper/term_sweeper.ini";
const std::string default_state   = home + "/.local/share/term_sweeper/";
const std::string default_log     = default_state + "log/debug.log";
const std::string default_profile = default_state + "profiles.term";
#endif

int main() {
    // create init directories if needed
    std::filesystem::create_directories(
        std::filesystem::path(default_log).parent_path()
    );
    plog::init(plog::debug, default_log.c_str(), 1'000'000, 5);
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

    LocalTransport transport{};
    std::thread server_thread = Server::CreateServer(transport);
    NCClient nc{transport};


    PLOGD << "Starting UI loop";
    nc.Run();

    server_thread.join();

    return 0;
};
