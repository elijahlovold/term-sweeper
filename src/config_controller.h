#pragma once

#include "SimpleIni.h"
#include "config_defaults.h"

#include <string>
#include <mutex>
#include <filesystem>
#include <fstream>

class ConfigController {
public:
    static void EnsureConfigExists(const std::string& path) {
        if (!std::filesystem::exists(path)) {
            std::ofstream out{path};
            out << DEFAULT_CONFIG;
        }
    }

    static ConfigController& getInstance() {
        static ConfigController instance;
        return instance;
    }

    bool load(const std::string& path) {
        std::lock_guard<std::mutex> lock(_mtx);
        _ini.Reset();
        _path = path;
        return _ini.LoadFile(path.c_str()) >= 0;
    }

    const char* get(const char* section,
                    const char* key,
                    const char* defaultValue = "") const {
        return _ini.GetValue(section, key, defaultValue);
    }

    char getChar(const char* section,
                 const char* key,
                 char defaultValue = ' ') const {
        const char* res = _ini.GetValue(section, key, "");
        return res && res[0] != '\0' ? res[0] : defaultValue;
    }

    long getLong(const char* section,
                 const char* key,
                 long defaultValue = 0) const {
        return _ini.GetLongValue(section, key, defaultValue);
    }

    bool getBool(const char* section,
                 const char* key,
                 bool defaultValue = false) const {
        return _ini.GetBoolValue(section, key, defaultValue);
    }

    void set(const char* section,
             const char* key,
             const char* value) {
        std::lock_guard<std::mutex> lock(_mtx);
        _ini.SetValue(section, key, value);
    }

    bool save() const {
        return _ini.SaveFile(_path.c_str()) >= 0;
    }

private:
    ConfigController() {
        _ini.SetUnicode();
    }

    ConfigController(const ConfigController&) = delete;
    ConfigController& operator=(const ConfigController&) = delete;

    mutable std::mutex _mtx;
    std::string _path;
    CSimpleIniA _ini;
};

