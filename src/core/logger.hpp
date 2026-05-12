#pragma once

#include <string>
#include <vector>
#include <deque>
#include <mutex>

namespace app {

enum class LogLevel {
    Info,
    Warning,
    Error,
    Debug
};

struct LogMessage {
    LogLevel level;
    std::string text;
};

// Logger: thread-safe ring buffer capturing application events across threads
class Logger
{
public:
    // Core logging operations
    static void Log(LogLevel level, const std::string& message);
    static void Info(const std::string& message) { Log(LogLevel::Info, message); }
    static void Warning(const std::string& message) { Log(LogLevel::Warning, message); }
    static void Error(const std::string& message) { Log(LogLevel::Error, message); }
    static void Debug(const std::string& message) { Log(LogLevel::Debug, message); }

    // Retrieve snapshot of logs safely for UI rendering
    static std::vector<LogMessage> GetMessages();
    static void Clear();

    // Render fully functional ImGui debug console window
    static void DrawConsole(bool* p_open);

private:
    static std::deque<LogMessage> s_messages;
    static std::mutex s_mutex;
    static const size_t kMaxMessages = 1000;
};

} // namespace app
