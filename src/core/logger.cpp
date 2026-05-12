#include "logger.hpp"
#include <imgui.h>
#include <iostream>

namespace app {

std::deque<LogMessage> Logger::s_messages;
std::mutex Logger::s_mutex;

void Logger::Log(LogLevel level, const std::string& message)
{
    std::lock_guard<std::mutex> lock(s_mutex);

    s_messages.push_back({ level, message });
    if (s_messages.size() > kMaxMessages)
    {
        s_messages.pop_front();
    }

    // Mirror to standard terminal outputs
    const char* prefix = "[INFO] ";
    if (level == LogLevel::Warning) prefix = "[WARN] ";
    else if (level == LogLevel::Error) prefix = "[ERR]  ";
    else if (level == LogLevel::Debug) prefix = "[DBG]  ";

    if (level == LogLevel::Error) {
        std::cerr << prefix << message << std::endl;
    } else {
        std::cout << prefix << message << std::endl;
    }
}

std::vector<LogMessage> Logger::GetMessages()
{
    std::lock_guard<std::mutex> lock(s_mutex);
    return std::vector<LogMessage>(s_messages.begin(), s_messages.end());
}

void Logger::Clear()
{
    std::lock_guard<std::mutex> lock(s_mutex);
    s_messages.clear();
}

void Logger::DrawConsole(bool* p_open)
{
    if (!*p_open)
        return;

    ImGui::SetNextWindowSize(ImVec2(640, 480), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Debug Console", p_open))
    {
        ImGui::End();
        return;
    }

    static bool filterInfo = true;
    static bool filterWarning = true;
    static bool filterError = true;
    static bool filterDebug = true;
    static bool autoScroll = true;

    if (ImGui::Button("Clear")) Clear();
    ImGui::SameLine();
    bool copyToClipboard = ImGui::Button("Copy");
    ImGui::SameLine();
    ImGui::Dummy(ImVec2(12, 0));
    ImGui::SameLine();
    ImGui::Checkbox("Info", &filterInfo, ImGuiCond_FirstUseEver);
    ImGui::SameLine();
    ImGui::Checkbox("Warning", &filterWarning, ImGuiCond_FirstUseEver);
    ImGui::SameLine();
    ImGui::Checkbox("Error", &filterError, ImGuiCond_FirstUseEver);
    ImGui::SameLine();
    ImGui::Checkbox("Debug", &filterDebug, ImGuiCond_FirstUseEver);
    ImGui::SameLine();
    ImGui::Dummy(ImVec2(12, 0));
    ImGui::SameLine();
    ImGui::Checkbox("Auto-Scroll", &autoScroll, ImGuiCond_FirstUseEver);

    ImGui::Separator();

    // Reserve space for border and separator
    const float footerHeightToReserve = ImGui::GetStyle().ItemSpacing.y + ImGui::GetFrameHeightWithSpacing();
    ImGui::BeginChild("ScrollingRegion", ImVec2(0, -footerHeightToReserve), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);

    std::vector<LogMessage> messages = GetMessages();

    if (copyToClipboard)
        ImGui::LogToClipboard();

    for (const auto& msg : messages)
    {
        if (msg.level == LogLevel::Info && !filterInfo) continue;
        if (msg.level == LogLevel::Warning && !filterWarning) continue;
        if (msg.level == LogLevel::Error && !filterError) continue;
        if (msg.level == LogLevel::Debug && !filterDebug) continue;

        ImVec4 color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); // White for Info/Debug
        const char* prefix = "[INFO] ";
        if (msg.level == LogLevel::Warning) {
            color = ImVec4(1.0f, 0.8f, 0.2f, 1.0f); // Orange
            prefix = "[WARN] ";
        } else if (msg.level == LogLevel::Error) {
            color = ImVec4(1.0f, 0.3f, 0.3f, 1.0f); // Red
            prefix = "[ERR]  ";
        } else if (msg.level == LogLevel::Debug) {
            color = ImVec4(0.6f, 0.6f, 0.6f, 1.0f); // Gray
            prefix = "[DBG]  ";
        }

        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextUnformatted(prefix);
        ImGui::PopStyleColor();
        ImGui::SameLine();
        ImGui::TextUnformatted(msg.text.c_str());
    }

    if (copyToClipboard)
        ImGui::LogFinish();

    if (autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);

    ImGui::EndChild();

    ImGui::Separator();
    ImGui::Text("Total logged messages: %zu / %zu", messages.size(), kMaxMessages);

    ImGui::End();
}

} // namespace app
