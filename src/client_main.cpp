#include "client_controller.h"
#include "server_controller.h"
#include "config_controller.h"

#include "plog/Log.h"
#include "plog/Initializers/RollingFileInitializer.h"
#include "lmdb++.h"

#include <unistd.h>
#include <xxhash.h>
#include <getopt.h>
#include <iostream>
#include <filesystem>
#include <thread>
#include <spawn.h>
#include <chrono>

#define VERSION "1.2.3"

#ifdef _WIN32
const char* home_env = std::getenv("USERPROFILE");
std::string home = home_env ? home_env : "C:\\";

const std::string default_config  = home + "\\AppData\\Roaming\\TermSweeper\\vim_sweeper.ini";
const std::string default_state   = home + "\\AppData\\Local\\TermSweeper\\";
const std::string default_client_log = default_state + "log\\client.log";
const std::string default_profile = default_state + "profiles.vterm";
#else
const char* home_env = std::getenv("HOME");
std::string home = home_env ? home_env : "~";

const std::string default_config  = home + "/.config/vim-sweeper/vim-sweeper.ini";
const std::string default_state   = home + "/.local/share/vim-sweeper/";
const std::string default_client_log = default_state + "log/client.log";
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
            case 'r':
                std::cout << "Running remote...\n";
                remote = true;
                break;
            default:
                std::cout << "Unknown option\n";
        }
    }
    const std::string* log = &default_client_log;

    // create init directories if needed
    std::filesystem::create_directories(
        std::filesystem::path(*log).parent_path()
    );
    plog::init(plog::debug, (*log).c_str(), 1'000'000, 5);
    PLOGD << "Starting Vim Sweeper";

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

    NCClient nc;

    const char* default_addr = config.get("CLIENT/TARGET", "address", fb_addr);
    const char* default_port_c = config.get("SERVER", "port", fb_port_c);
    PLOGD << "Connecting to default server: " << default_addr << ":" << default_port_c;

    extern char **environ;
    if (!nc.OpenRemote(default_addr, default_port_c)) {
        pid_t pid;
        int status = posix_spawnp(
            &pid,
            "vim-sweeper-server",
            nullptr,
            nullptr,
            (char* const[]){"vim-sweeper-server", nullptr},
            environ
        );

        if (status != 0) {
            PLOGD << "Failed to spawn server\n";
            return EXIT_FAILURE;
        }
        PLOGD << "Spawned new server";

        int i{};
        for (; i < 20; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            if (nc.OpenRemote(default_addr, default_port_c)) break;
        }
        if (i >= 20) {
            PLOGD << "Failed to connect to local server";
            return EXIT_FAILURE;
        }
    }

    nc.RunClient();

    return EXIT_SUCCESS;
};
