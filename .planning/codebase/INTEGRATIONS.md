---
focus: tech
last_mapped: 2026-05-12
---

# Integrations

## Vulkan Integration

- **Backend:** ImGui's `imgui_impl_vulkan.cpp` backend
- **Volk:** Optional (`IMGUI_IMPL_VULKAN_USE_VOLK`) — not currently enabled
- **Integration points:**
  - `src/core/vulkan.cpp` — Full Vulkan lifecycle management (instance, device, swapchain, frames)
  - `src/core/vulkan.hpp` — VulkanContext class exposing handles to ImGui and Application
  - `src/core/imgui_wrapper.cpp` — ImGui Vulkan backend initialization using VulkanContext handles

**Key Vulkan features used:**
- Swapchain with triple buffering (min 2 images)
- Render pass with single subpass
- Command buffer recording per frame
- Semaphore/fence synchronization
- Debug report callback (MSVC _DEBUG builds only)
- Portability enumerations (VK_KHR_portability_enumeration)

## ImGui Integration

- **SDL3 backend:** `imgui_impl_sdl3.cpp` — Event processing, input state
- **Vulkan backend:** `imgui_impl_vulkan.cpp` — Rendering to Vulkan command buffers
- **Integration points:**
  - `src/core/imgui_wrapper.cpp` — Context creation, style customization, frame management
  - `src/core/application.cpp` — UI rendering (`RenderUI()`), demo window, debug console

**Custom styling:** Dark theme with glassmorphism-inspired colors, rounded corners (6-8px), custom button palette.

## SDL3 Integration

- **Windowing:** `SDL_CreateWindow` with `SDL_WINDOW_VULKAN | SDL_WINDOW_HIGH_PIXEL_DENSITY`
- **Event loop:** `SDL_PollEvent` with ImGui integration via `ImGui_ImplSDL3_ProcessEvent`
- **Input:** Raw Input (Win32 `RegisterRawInputDevices`), gamepad buttons, Windows message hook
- **Audio:** `SDL_OpenAudioDeviceStream` for procedural audio synthesis
- **Tray:** `SDL_CreateTray`, `SDL_TrayMenu`, `SDL_TrayEntry` for system tray functionality
- **HiDPI:** `SDL_GetDisplayContentScale` for scaled window dimensions and ImGui sizes

## Platform-Specific Integrations

### Windows (active)
- `src/core/input_manager.cpp` — Win32-specific raw keyboard input via `RegisterRawInputDevices`
- `SDL_SetWindowsMessageHook` for raw input message interception
- `HWND` extraction from SDL window via `SDL_PROP_WINDOW_WIN32_HWND_POINTER`

### Non-Windows (stubbed)
- `src/core/input_manager.cpp` — Conditional compilation (`#ifdef _WIN32`) with empty stubs
- Global keyboard capture prints warning on non-Windows platforms

## Configuration Storage

- **Format:** JSON via nlohmann/json library
- **File:** `config.json` (application directory)
- **Settings persisted:** `minimizeToTray`, `closeToTray`, `startMinimizedToTray`, `vsyncMode`, `targetFPS`
- **Load/Save:** `src/config/config.cpp` — graceful fallback on missing file (first run)
