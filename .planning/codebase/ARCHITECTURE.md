---
focus: arch
last_mapped: 2026-05-12
---

# Architecture

## Overview

gui-test-app is a **layered, subsystem-based architecture** built around a central `Application` orchestrator class. The application follows a **component-composition** pattern where the Application class owns and coordinates all subsystem instances.

## Architectural Pattern

**Subsystem Composition with Central Orchestrator**

The architecture is organized into three logical layers:

1. **Application Layer** — `Application` class (`src/core/application.cpp`) orchestrates initialization, main loop, and shutdown of all subsystems
2. **Subsystem Layer** — Independent subsystems (Vulkan, ImGui, Input, Task, Audio, Logger) with well-defined interfaces
3. **Configuration Layer** — `Config` struct (`src/config/`) for persistent settings

## Subsystem Dependency Graph

```
                    Application
                   /    |    |    \
                  /     |    |     \
            Vulkan  ImGui  Input  TaskManager  AudioManager  Logger
              |       |
              |       +------ (ImGui depends on Vulkan for rendering)
              |
         nlohmann/json (via Config)
```

**Dependency rules:**
- `Application` depends on all subsystems (ownership)
- `ImGuiContext` depends on `VulkanContext` for rendering
- `Logger` has no dependencies (pure utility, used everywhere)
- `Config` depends only on nlohmann/json
- Subsystems are otherwise independent of each other

## Initialization Sequence

The Application class enforces a strict initialization order in `Initialize()`:

1. **TaskManager** — Background worker pool (no dependencies)
2. **Config** — Load settings (no dependencies)
3. **SDL3** — Video, gamepad, audio subsystems
4. **AudioManager** — Requires SDL audio initialized
5. **Window** — SDL window creation
6. **VulkanContext** — Instance, device, descriptor pool
7. **Surface + Swapchain** — Requires window and Vulkan device
8. **ImGuiContext** — Requires Vulkan surface and swapchain
9. **InputManager** — Requires window HWND
10. **Tray** — System tray setup
11. **Show window** — After all rendering is ready (no flash)

## Shutdown Sequence

Reverse order of initialization (RAII destructor):

1. TaskManager (background workers)
2. AudioManager
3. Tray
4. ImGui (backends, context)
5. Vulkan (swapchain, device, instance)
6. SDL window
7. SDL

## Main Loop Architecture

The main loop (`Application::Run()`) follows a **poll-and-render** pattern:

```
while (!quit) {
    // 1. Event polling (SDL + ImGui + InputManager)
    // 2. Skip render if minimized/hidden
    // 3. Handle resize (swapchain rebuild if needed)
    // 4. Render frame (ImGui new frame → UI → Vulkan begin → render → present)
    // 5. Frame pacing (VRR-aware FPS capping)
}
```

**Frame pacing strategy:**
- VRR (Variable Refresh Rate) optimized: Mailbox mode with optional FPS cap
- Target FPS calculation: `refreshRate - 3` for VRR optimal
- Spin-wait with `SDL_Delay` for precise frame timing
- Skips rendering when window is minimized or hidden

## Resize Handling

- Monitors `VulkanContext::NeedsRebuild()` flag and explicit size changes
- Rebuilds swapchain and framebuffers on resize
- Resets frame index to 0 after rebuild
- Exception-safe: catches rebuild failures, retries next frame

## Threading Model

- **Single-threaded rendering:** All Vulkan/ImGui calls on main thread
- **Background worker pool:** `TaskManager` uses a single `std::jthread` with a task queue
- **Task submission:** Template method `Enqueue()` returns `std::future` for synchronization
- **Logger:** Thread-safe via `std::mutex` with ring buffer (max 1000 messages)

## Error Handling

- **Vulkan:** `VulkanError::ThrowIfFailed()` — throws `std::runtime_error` on failure
- **Application:** `Initialize()` returns bool; `Run()` returns exit code
- **Subsystems:** Constructor/destructor RAII cleanup; `Shutdown()` methods for explicit teardown
- **Worker tasks:** Try-catch around task execution with logging
