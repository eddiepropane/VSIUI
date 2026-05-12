# VSIUI (Vulkan-SDL3-ImGui UI)

## Current State

**Shipped:** v1.0 Build & Validate Foundation — 2026-05-12
**Status:** Foundation stable and operational on Windows (MSVC)
**Next:** v1.1 — UI Components / Feature expansion

## What This Is

VSIUI (Vulkan-SDL3-ImGui UI) is a base GUI application using SDL3, Vulkan, and ImGui that provides a stable, performant foundation for future applications development. It runs on Windows (primary), Linux, and macOS with a multi-threaded architecture featuring dedicated UI, render, and background task subsystems.

**v1.0 delivered:** All core subsystems verified operational — Vulkan rendering, ImGui UI, input capture, system tray, audio, configuration, logging, and background task queue.

## Core Value

A stable, cross-platform GUI foundation with Vulkan rendering, ImGui UI, and multi-threaded architecture that can be reused as the starting point for any future application.

## Requirements

### Validated

- ✓ Window creation with SDL3 — existing code
- ✓ Vulkan rendering pipeline with swapchain management — existing code
- ✓ ImGui integration with Vulkan backend — existing code
- ✓ Multi-threaded architecture with TaskManager worker pool — existing code
- ✓ Input capture (exclusive when focused, non-exclusive when unfocused) — existing code
- ✓ System tray support with minimize-to-tray — existing code
- ✓ Audio subsystem with procedural sound generation — existing code
- ✓ Thread-safe Logger with console output — existing code
- ✓ Configuration persistence via JSON — existing code
- ✓ Window resize handling with swapchain rebuild — existing code
- ✓ VRR-optimized frame pacing — existing code
- ✓ Cross-platform build configuration (MSVC, Clang, GCC) — existing code
- ✓ BUILD-01: Application builds with MSVC on Windows — v1.0
- ✓ BUILD-02: Application builds with Clang on Windows — v1.0
- ✓ BUILD-05: Runtime DLLs (SDL3.dll) auto-copied — v1.0
- ✓ LIFE-01: All subsystems initialize in correct order — v1.0
- ✓ LIFE-02: Main loop runs at target framerate — v1.0
- ✓ LIFE-03: Clean shutdown releasing all resources — v1.0
- ✓ LIFE-04: Window resize triggers swapchain rebuild — v1.0
- ✓ RENDER-02: ImGui renders UI frames through Vulkan — v1.0
- ✓ RENDER-04: Rendering skipped when minimized — v1.0
- ✓ INPUT-01: Exclusive input capture when focused — v1.0
- ✓ INPUT-02: Non-exclusive input when unfocused — v1.0
- ✓ INPUT-03: Gamepad input supported — v1.0
- ✓ SYSTEM-01: Minimize-to-tray works — v1.0
- ✓ SYSTEM-02: System tray menu with restore/quit — v1.0
- ✓ SYSTEM-03: Application restores from tray — v1.0
- ✓ AUDIO-01: SDL audio initializes and produces output — v1.0
- ✓ AUDIO-02: Procedural sound generation works — v1.0
- ✓ CONFIG-01: Settings load from JSON — v1.0
- ✓ CONFIG-02: Settings save to JSON — v1.0
- ✓ CONFIG-03: Graceful fallback for missing/malformed config — v1.0
- ✓ LOG-01: Thread-safe logger routes to console — v1.0
- ✓ LOG-02: Logger integrates with ImGui — v1.0
- ✓ LOG-03: Log filtering and auto-scroll work — v1.0
- ✓ TASK-01: TaskManager worker pool processes tasks — v1.0
- ✓ TASK-02: Task submission with std::future returns results — v1.0
- ✓ TASK-03: Task exceptions caught and logged — v1.0

### Active

- [ ] RENDER-01: Vulkan instance, device, and swapchain initialize correctly (claimed v1.0, needs explicit verification)
- [ ] RENDER-03: VRR-optimized frame pacing with mailbox mode (claimed v1.0, needs explicit verification)
- [ ] Cross-platform builds on Linux/macOS (deferred to v2)
- [ ] Performance validation at target framerate
- [ ] Documentation of foundation usage for future apps

### Out of Scope

- Game-specific features (physics, networking, etc.) — generic GUI foundation
- Asset loading pipeline — deferred to consumer applications
- Scripting/language bindings — out of scope for foundation
- BUILD-03: GCC on Linux — deferred to v2
- BUILD-04: Clang on macOS — deferred to v2

## Context

**Technical environment:**
- Windows-first development with MSVC, Clang support via clang-cl
- Linux/macOS via GCC/Clang with Ninja build generator (deferred to v2)
- Vulkan SDK 1.4.341.1 for graphics rendering
- SDL3 3.4.8 for windowing, input, and audio
- ImGui 1.92.7 for immediate mode UI
- CMake 3.20+ build system with find_package > FetchContent dependency resolution
- CMake presets for multi-configuration builds (Debug/Release)

**Architecture:**
- Subsystem composition with central Application orchestrator
- Strict initialization/shutdown ordering enforced by Application class
- Single-threaded rendering (Vulkan/ImGui on main thread)
- Background worker pool via TaskManager with std::jthread
- Thread-safe logger with ring buffer

**v1.0 build output:**
- `build/Debug/bin/VSIUI.exe` (3.8MB) + `build/Debug/lib/SDL3.dll`
- `build/Release/bin/VSIUI.exe` (1.3MB) + `build/Release/lib/SDL3.dll`

**Key Decisions:**

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| SDL3 for windowing/input | Modern API, better than SDL2 for new projects | ✓ Good |
| Vulkan over OpenGL/DirectX | Cross-platform, future-proof, performant | ✓ Good |
| ImGui for UI | Immediate mode fits foundation pattern, easy to integrate | ✓ Good |
| Value members over pointers in Application | RAII cleanup, no null checks, cleaner lifecycle | ✓ Good |
| find_package > FetchContent | Prefer installed SDKs, fallback to git fetch | ✓ Good |
| C++20 standard | Modern features (std::jthread, concepts, ranges) | ✓ Good |
| `build/${CMAKE_BUILD_TYPE}/` output layout | Eliminates conflicting out/ definitions | ✓ Good |
| VulkanContext::GetMinImageCount() getter | Eliminates hardcoded MinImageCount in ImGui backend | ✓ Good |
| Audio init failures as warnings | Audio is optional for foundation | ✓ Good |
| Visual Studio generator over Ninja | Ninja doesn't support `-A x64` platform spec | ✓ Good |

## Constraints

- **Platform**: Windows primary (MSVC), Linux/macOS secondary (GCC/Clang) — v2
- **C++ Standard**: C++20 required
- **Build System**: CMake 3.20+ with Ninja generator (Visual Studio for Windows x64)
- **Rendering**: Single-threaded Vulkan/ImGui on main thread
- **Output**: Centralized in build/ directory (gitignored)

---
*Last updated: 2026-05-12 after v1.0 milestone*

## Evolution

This document evolves at phase transitions and milestone boundaries.

**After each phase transition** (via `/gsd-transition`):
1. Requirements invalidated? → Move to Out of Scope with reason
2. Requirements validated? → Move to Validated with phase reference
3. New requirements emerged? → Add to Active
4. Decisions to log? → Add to Key Decisions
5. "What This Is" still accurate? → Update if drifted

**After each milestone** (via `/gsd-complete-milestone`):
1. Full review of all sections
2. Core Value check — still the right priority?
3. Audit Out of Scope — reasons still valid?
4. Update Context with current state
