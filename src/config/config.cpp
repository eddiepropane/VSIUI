#include "config.hpp"

#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace app {

bool Config::Load(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open()) {
        // It's normal for the file to not exist on first run.
        return false;
    }

    try {
        nlohmann::json j;
        file >> j;

        if (j.contains("minimizeToTray") && j["minimizeToTray"].is_boolean()) {
            minimizeToTray = j["minimizeToTray"];
        }
        if (j.contains("closeToTray") && j["closeToTray"].is_boolean()) {
            closeToTray = j["closeToTray"];
        }
        if (j.contains("startMinimizedToTray") && j["startMinimizedToTray"].is_boolean()) {
            startMinimizedToTray = j["startMinimizedToTray"];
        }
        if (j.contains("vsyncMode") && j["vsyncMode"].is_number_integer()) {
            vsyncMode = j["vsyncMode"];
        }
        if (j.contains("targetFPS") && j["targetFPS"].is_number_integer()) {
            targetFPS = j["targetFPS"];
        }

        return true;
    }
    catch (const nlohmann::json::exception& e) {
        std::cerr << "Failed to parse config file: " << e.what() << std::endl;
        return false;
    }
}

bool Config::Save(const std::string& filepath) const
{
    try {
        nlohmann::json j;
        j["minimizeToTray"] = minimizeToTray;
        j["closeToTray"] = closeToTray;
        j["startMinimizedToTray"] = startMinimizedToTray;
        j["vsyncMode"] = vsyncMode;
        j["targetFPS"] = targetFPS;

        std::ofstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        // Write with pretty printing (4 spaces indent)
        file << j.dump(4) << std::endl;
        return true;
    }
    catch (const nlohmann::json::exception& e) {
        std::cerr << "Failed to save config file: " << e.what() << std::endl;
        return false;
    }
}

} // namespace app
