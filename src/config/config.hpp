#pragma once

#include <string>

namespace app {

struct Config
{
    // Settings
    bool minimizeToTray = false;
    bool closeToTray = false;
    bool startMinimizedToTray = false;
    int vsyncMode = 1; // 0: Standard VSync (FIFO), 1: Fast VSync (Mailbox), 2: VSync Off (Immediate)
    int targetFPS = 0; // 0: Unlimited, >0: target frame rate cap


    // Load settings from a JSON file.
    // Returns true if successful, false if the file doesn't exist or is invalid.
    bool Load(const std::string& filepath);

    // Save current settings to a JSON file.
    // Returns true if successful.
    bool Save(const std::string& filepath) const;
};

} // namespace app
