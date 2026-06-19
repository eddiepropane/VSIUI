#include "application.hpp"
#include "imgui_wrapper.hpp"
#include "vulkan.hpp"


#include <imgui.h>
#include <imgui_impl_sdl3.h>

#include <chrono>
#include <iostream>
#include <stdio.h>


// VulkanError::ThrowIfFailed used internally by VulkanContext methods
// for all VkResult checks. Application class delegates to wrapper methods.

namespace app {

// =============================================================================
// Constructor / Destructor
// =============================================================================

Application::Application() = default;

Application::~Application() { Shutdown(); }

// =============================================================================
// CreateWindow
// =============================================================================

SDL_Window *Application::CreateWindow() {
  // Get display content scale for HiDPI-aware dimensions
  int displayIndex = SDL_GetPrimaryDisplay();
  if (displayIndex < 0) {
    Logger::Warning("SDL_GetPrimaryDisplay failed, using fallback");
    displayIndex = 0;
  }
  float scale = SDL_GetDisplayContentScale(displayIndex);

  // Set scaled window dimensions
  m_width = static_cast<int>(1280 * scale);
  m_height = static_cast<int>(720 * scale);

  // Window flags: SDL_WINDOW_HIDDEN (NOT SHOWN — prevents flash),
  // SDL_WINDOW_HIGH_PIXEL_DENSITY for HiDPI support
  Uint32 flags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN |
                 SDL_WINDOW_HIGH_PIXEL_DENSITY;

  // Create the window
  m_window = SDL_CreateWindow(m_title.c_str(), m_width, m_height, flags);
  if (m_window == nullptr) {
    throw std::runtime_error(std::string("SDL_CreateWindow: ") +
                             SDL_GetError());
  }

  // Center window on screen
  SDL_SetWindowPosition(m_window, SDL_WINDOWPOS_CENTERED,
                        SDL_WINDOWPOS_CENTERED);

  // Cache window ID for event filtering
  m_windowID = SDL_GetWindowID(m_window);

  return m_window;
}

// =============================================================================
// Initialize
// =============================================================================

bool Application::Initialize() {
  Logger::Info("Application: Bootstrapping framework infrastructure");

  // Initialize auxiliary background foundations
  m_taskQueue.Initialize();

  // 0. Load config
  m_config.Load("config.json");
  m_vulkan.SetVSyncMode(m_config.vsyncMode);

  // 1. Initialize SDL for video, gamepad, and audio
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD | SDL_INIT_AUDIO)) {
    throw std::runtime_error(std::string("SDL_Init: ") + SDL_GetError());
  }

  // 2. Initialize audio subsystem (requires SDL audio subsystem initialized)
   if (!m_audioManager.Initialize()) {
     Logger::Warning("AudioManager: Audio subsystem unavailable — continuing without audio");
   }

  // 3. Create the SDL window
  m_window = CreateWindow();

  // 3. Initialize Vulkan: instance, device, descriptor pool
  if (!m_vulkan.Initialize(m_window)) {
    throw std::runtime_error("VulkanContext::Initialize failed");
  }

  // 4. Create surface and swapchain
  if (!m_vulkan.CreateSurfaceAndSwapchain(m_window, m_width, m_height)) {
    throw std::runtime_error("VulkanContext::CreateSurfaceAndSwapchain failed");
  }

  // 5. Initialize ImGui: context, backends, fonts
  m_imgui.Initialize(m_window, m_vulkan);

  // 6. Set Vulkan context reference for ImGui rendering (CR-02)
  m_imgui.SetVulkanContext(m_vulkan);

  // 7. Show window after Vulkan is ready (no flash — RESEARCH.md anti-pattern)
  if (!m_config.startMinimizedToTray) {
    SDL_ShowWindow(m_window);
  }

  // 8. Setup Tray
  SetupTray();

  // 9. Setup Input Manager
  m_inputManager.Initialize(m_window);

  // Test Bindings
  m_inputManager.BindGlobalKey(0x79, []() { // VK_F10
    std::cout << "Global action triggered via Keyboard (F10)!" << std::endl;
  });
  m_inputManager.BindGamepadButton(SDL_GAMEPAD_BUTTON_START, []() {
    std::cout << "Global action triggered via Gamepad (Start)!" << std::endl;
  });

  return true;
}

// =============================================================================
// Run — Main loop
// =============================================================================

int Application::Run() {
  if (!Initialize())
    return 1;

  m_lastFrameTimeNs = SDL_GetTicksNS();
  bool done = false;
  while (!done) {
    // Poll events
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL3_ProcessEvent(&event);
      m_inputManager.ProcessEvent(event);

      if (event.type == SDL_EVENT_QUIT)
        done = true;
      if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
          event.window.windowID == m_windowID) {
        if (m_config.closeToTray) {
          Logger::Info("Application: Window closed to tray");
          m_audioManager.PlayNotificationChime();
          SDL_HideWindow(m_window);
        } else {
          done = true;
        }
      }
      if (event.type == SDL_EVENT_WINDOW_MINIMIZED &&
          event.window.windowID == m_windowID) {
        if (m_config.minimizeToTray &&
            (SDL_GetTicksNS() - m_lastRestoreTime > 500'000'000ULL)) {
          Logger::Info("Application: Window minimized to tray");
          m_audioManager.PlayNotificationChime();
          SDL_HideWindow(m_window);
        }
      }
    }

    // Skip rendering when minimized or hidden
    SDL_WindowFlags windowFlags = SDL_GetWindowFlags(m_window);
    if ((windowFlags & SDL_WINDOW_MINIMIZED) ||
        (windowFlags & SDL_WINDOW_HIDDEN)) {
      SDL_Delay(10);
      continue;
    }

    // Handle resize
    HandleResize();

    // Render one frame
    ProcessFrame();

    // Implement VRR / Target FPS Frame Pacing
    if (m_config.targetFPS > 0) {
      Uint64 targetDurationNs = static_cast<Uint64>(1'000'000'000ULL / m_config.targetFPS);
      Uint64 now = SDL_GetTicksNS();
      Uint64 elapsed = now - m_lastFrameTimeNs;
      if (elapsed < targetDurationNs) {
        Uint64 remainingNs = targetDurationNs - elapsed;
        if (remainingNs > 2'000'000ULL) {
          std::this_thread::sleep_for(std::chrono::nanoseconds(remainingNs - 1'000'000ULL));
        }
        // Brief yield to avoid busy-waiting at the boundary
        while (SDL_GetTicksNS() - m_lastFrameTimeNs < targetDurationNs) {
          std::this_thread::yield();
        }
      }
    }
    m_lastFrameTimeNs = SDL_GetTicksNS();
  }

  return 0;
}

// =============================================================================
// HandleResize
// =============================================================================

void Application::HandleResize() {
  int width = 0, height = 0;
  SDL_GetWindowSize(m_window, &width, &height);

  // Check if rebuild is needed:
  // - VulkanContext says so (NeedsRebuild), OR
  // - Explicit size change (width/height differ from stored)
  // - AND not minimized (width/height > 0)
  bool needsRebuild =
      m_vulkan.NeedsRebuild() || (width != m_width || height != m_height);

  if (needsRebuild && width > 0 && height > 0) {
    try {
      m_vulkan.RebuildSwapchain(width, height);
      m_width = width;
      m_height = height;
      // Reset frame index
      m_vulkan.GetWindowData()->FrameIndex = 0;
    } catch (const std::exception &e) {
      fprintf(stderr, "Swapchain rebuild failed: %s\n", e.what());
      fflush(stderr);
      // Don't update dimensions — retry next frame
    }
  }
}

// =============================================================================
// ProcessFrame
// =============================================================================

void Application::ProcessFrame() {
  // Start ImGui frame
  m_imgui.NewFrame();

  // Render UI
  RenderUI();

  // Render ImGui to its internal draw data
  m_imgui.Render();
  ImDrawData *draw_data = ImGui::GetDrawData();

  // Check if minimized (don't try to draw if size is invalid)
  const bool is_minimized =
      (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);
  if (is_minimized)
    return;

  // Begin Vulkan frame (acquires swapchain image)
  try {
    if (m_vulkan.BeginFrame()) {
      // Record ImGui primitives into Vulkan command buffer
      m_vulkan.RenderDrawData(draw_data);

      // End Vulkan frame and present to swapchain
      m_vulkan.EndFrameAndPresent();
    }
  } catch (const std::exception &e) {
    fprintf(stderr, "Vulkan frame error: %s — will rebuild swapchain\n", e.what());
    fflush(stderr);
    m_vulkan.SetSwapChainRebuild(true);
  }
}

// =============================================================================
// RenderUI
// =============================================================================

void Application::RenderUI() {
  if (m_showDemoWindow)
    ImGui::ShowDemoWindow(&m_showDemoWindow);

  if (m_showAboutWindow) {
    ImGui::Begin("About", &m_showAboutWindow);
    ImGui::Text("gui-test-app — Vulkan + ImGui Foundation");
    ImGui::Text("SDL3 %d.%d.%d", SDL_MAJOR_VERSION, SDL_MINOR_VERSION,
                SDL_MICRO_VERSION);
    ImGui::End();
  }

  // Show "Hello, world!" window (from example_sdl3_vulkan)
  ImGui::Begin("Hello, world!");
  ImGui::Text("This is some useful text.");
  ImGui::Checkbox("Demo Window", &m_showDemoWindow);
  ImGui::Checkbox("Another Window", &m_showAboutWindow);
  ImGui::Checkbox("Debug Log Console", &m_showLogConsole);

  ImGui::Separator();
  ImGui::Text("Background Worker Pool Demonstration");
  if (ImGui::Button("Dispatch Heavy Task to Worker Thread")) {
    Logger::Info("MainThread: Enqueueing heavy computational task...");
    m_taskQueue.Enqueue([]() {
      Logger::Debug("WorkerThread: Task executing (simulating 1.5s heavy load)...");
      SDL_Delay(1500);
      Logger::Info("WorkerThread: Heavy load task completed successfully!");
    });
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Offloads a sleep simulation to the jthread background pool.\nObserve that the UI and framerate remain completely responsive!");
  }

  ImGui::Separator();
  ImGui::Text("Display & VSync Settings (VRR Optimized)");

  SDL_DisplayID displayID = SDL_GetPrimaryDisplay();
  const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(displayID);
  float refreshRate = mode ? mode->refresh_rate : 60.0f;
  ImGui::Text("Primary Monitor Refresh Rate: %.1f Hz", refreshRate);

  bool configChanged = false;

  const char* vsyncItems[] = { "Standard VSync (FIFO)", "Fast VSync (Mailbox)", "VSync Off (Immediate)" };
  if (ImGui::Combo("VSync Mode", &m_config.vsyncMode, vsyncItems, 3)) {
    m_vulkan.SetVSyncMode(m_config.vsyncMode);
    configChanged = true;
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Mailbox provides unthrottled rendering with zero tearing (ideal for Fast VSync).\nStandard FIFO locks to monitor refresh rate.\nImmediate disables VSync (minimum latency but tears).");
  }

  if (ImGui::SliderInt("Target FPS Cap", &m_config.targetFPS, 0, 360, m_config.targetFPS == 0 ? "Unlimited" : "%d FPS")) {
    configChanged = true;
  }
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("Set to 0 for unlimited framerate.\nFor VRR (G-Sync/FreeSync) displays in Mailbox mode, capping FPS slightly below max refresh rate\nprevents maxing out monitor refresh rate and reduces GPU/CPU load while maintaining low latency.");
  }

  if (mode && refreshRate > 30.0f) {
    int vrrOptimalFPS = static_cast<int>(refreshRate - 3.0f);
    if (vrrOptimalFPS < 30) vrrOptimalFPS = 30;

    if (ImGui::Button("Set VRR Optimal Cap")) {
      m_config.targetFPS = vrrOptimalFPS;
      configChanged = true;
    }
    if (ImGui::IsItemHovered()) {
      ImGui::SetTooltip("Sets FPS cap to %d (Max Refresh - 3) to stay perfectly within the VRR window.", vrrOptimalFPS);
    }
  }

  ImGui::Separator();

  if (ImGui::Checkbox("Minimize to Tray", &m_config.minimizeToTray))
    configChanged = true;
  if (ImGui::Checkbox("Close to Tray", &m_config.closeToTray))
    configChanged = true;
  if (ImGui::Checkbox("Start Minimized to Tray",
                      &m_config.startMinimizedToTray))
    configChanged = true;

  if (configChanged) {
    app::Config configCopy = m_config;
    m_taskQueue.Enqueue([configCopy]() {
      configCopy.Save("config.json");
    });
  }
  ImGui::Separator();

  ImGui::SliderFloat("float", &m_clearR, 0.0f, 1.0f);
  ImGui::SameLine();
  ImGui::SliderFloat("green", &m_clearG, 0.0f, 1.0f);
  ImGui::SameLine();
  ImGui::SliderFloat("blue", &m_clearB, 0.0f, 1.0f);
  if (ImGui::Button("Button"))
    m_frameCounter++;
  ImGui::SameLine();
  ImGui::Text("counter = %d", m_frameCounter);
  // Guard against division by zero (WR-03)
  float framerate = ImGui::GetIO().Framerate;
  if (framerate > 0.0f) {
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)",
                1000.0f / framerate, framerate);
  } else {
    ImGui::Text("Application average N/A ms/frame (calculating FPS...)");
  }
  ImGui::End();

  // Render fully interactive Debug Log Console view
  Logger::DrawConsole(&m_showLogConsole);
}

// =============================================================================
// Shutdown
// =============================================================================

void Application::Shutdown() {
  Logger::Info("Application: Tearing down framework sub-components");

  // Destroy in reverse order of initialization:
  // 0. Auxiliary background workers
  m_taskQueue.Shutdown();
  m_audioManager.Shutdown();

  // 0b. Tray
  DestroyTray();

  // 1. ImGui (backends, context)
  m_imgui.Shutdown();

  // 2. Vulkan (swapchain, device, instance)
  m_vulkan.Shutdown();

  // 3. SDL window
  if (m_window) {
    SDL_DestroyWindow(m_window);
    m_window = nullptr;
  }

  // 4. SDL
  SDL_Quit();
}

// =============================================================================
// Tray Logic
// =============================================================================

static void SDLCALL TrayShowCallback(void *userdata,
                                     [[maybe_unused]] SDL_TrayEntry *entry) {
  auto *app = static_cast<Application *>(userdata);
  if (app)
    app->RestoreFromTray();
}

static void SDLCALL TrayQuitCallback(void *userdata,
                                     [[maybe_unused]] SDL_TrayEntry *entry) {
  auto *app = static_cast<Application *>(userdata);
  if (app) {
    SDL_Event quit_event;
    SDL_zero(quit_event);
    quit_event.type = SDL_EVENT_QUIT;
    SDL_PushEvent(&quit_event);
  }
}

void Application::SetupTray() {
  // Create a simple red 32x32 surface for the tray icon
  SDL_Surface *icon = SDL_CreateSurface(32, 32, SDL_PIXELFORMAT_RGBA8888);
  if (icon) {
    SDL_FillSurfaceRect(icon, NULL, SDL_MapSurfaceRGBA(icon, 255, 0, 0, 255));
  }

  m_tray = SDL_CreateTray(icon, "gui-test-app");
  if (m_tray) {
    m_trayMenu = SDL_CreateTrayMenu(m_tray);
    if (m_trayMenu) {
      m_trayShowEntry =
          SDL_InsertTrayEntryAt(m_trayMenu, -1, "Show", SDL_TRAYENTRY_BUTTON);
      if (m_trayShowEntry) {
        SDL_SetTrayEntryCallback(m_trayShowEntry, TrayShowCallback, this);
      }
      m_trayQuitEntry =
          SDL_InsertTrayEntryAt(m_trayMenu, -1, "Quit", SDL_TRAYENTRY_BUTTON);
      if (m_trayQuitEntry) {
        SDL_SetTrayEntryCallback(m_trayQuitEntry, TrayQuitCallback, this);
      }
    }
  }

  if (icon) {
    SDL_DestroySurface(icon);
  }
}

void Application::DestroyTray() {
  if (m_tray) {
    SDL_DestroyTray(m_tray);
    m_tray = nullptr;
  }
  m_trayMenu = nullptr;
  m_trayShowEntry = nullptr;
  m_trayQuitEntry = nullptr;
}

void Application::RestoreFromTray() {
  if (m_window) {
    Logger::Info("Application: Restored window from system tray");
    m_lastRestoreTime = SDL_GetTicksNS();
    SDL_ShowWindow(m_window);
    SDL_RestoreWindow(m_window);
    SDL_RaiseWindow(m_window);
  }
}

} // namespace app
