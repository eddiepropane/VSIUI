#pragma once

#include <SDL3/SDL.h>
#include <SDL3/SDL_tray.h>
#include <string>

// Include full type definitions — value members need complete types
#include "vulkan.hpp"
#include "imgui_wrapper.hpp"
#include "../config/config.hpp"
#include "input_manager.hpp"
#include "logger.hpp"
#include "task_manager.hpp"
#include "audio_manager.hpp"

namespace app {

// Application: orchestrates the complete GUI foundation pipeline
// - Window creation with SDL3
// - Vulkan instance, device, swapchain initialization
// - ImGui integration with Vulkan backend
// - Main event/render loop with resize handling
// - Clean shutdown
class Application
{
public:
    Application();
    ~Application();

    // Non-copyable
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    // Run the application main loop
    // Returns 0 on clean exit, non-zero on error
    int Run();

    // Tray interaction
    void RestoreFromTray();

private:
    // Initialize all subsystems: SDL, Vulkan, ImGui
    bool Initialize();

    // Create the SDL window
    SDL_Window* CreateWindow();

    // Process one frame: events, resize check, render, present
    void ProcessFrame();

    // Handle window resize: recreate swapchain and framebuffers
    void HandleResize();

    // Render one frame of ImGui UI
    void RenderUI();

    // Clean up all subsystems in reverse order
    void Shutdown();

    // Tray logic
    void SetupTray();
    void DestroyTray();

    // State
    std::string m_title = "gui-test-app";
    int m_width = 1280;
    int m_height = 720;

    // SDL window
    SDL_Window* m_window = nullptr;

    // Core subsystems
    app::VulkanContext m_vulkan;
    app::ImGuiContext m_imgui;
    app::InputManager m_inputManager;
    app::TaskManager m_taskManager;
    app::AudioManager m_audioManager;

    // UI state
    bool m_showDemoWindow = true;
    bool m_showAboutWindow = false;
    bool m_showLogConsole = true;
    float m_clearR = 0.45f;
    float m_clearG = 0.55f;
    float m_clearB = 0.60f;
    int m_frameCounter = 0;

    // Config and state
    app::Config m_config;
    bool m_quitRequested = false;
    SDL_WindowID m_windowID = 0;
    Uint64 m_lastRestoreTime = 0;
    Uint64 m_lastFrameTimeNs = 0;

    // Tray API state
    SDL_Tray* m_tray = nullptr;
    SDL_TrayMenu* m_trayMenu = nullptr;
    SDL_TrayEntry* m_trayShowEntry = nullptr;
    SDL_TrayEntry* m_trayQuitEntry = nullptr;
};

} // namespace app
