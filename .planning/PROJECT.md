# gui-test-app

## What This Is

gui-test-app is a base GUI application using SDL3, Vulkan, and ImGui that provides a stable, performant foundation for future applications development. It runs on Windows (primary), Linux, and macOS with a multi-threaded architecture featuring dedicated UI, render, and background task subsystems.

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

### Active

- [ ] Verify application builds and runs on Windows
- [ ] Verify cross-platform builds on Linux/macOS
- [ ] Performance validation at target framerate
- [ ] Documentation of foundation usage for future apps

### Out of Scope

- Game-specific features (physics, networking, etc.) — generic GUI foundation
- Asset loading pipeline — deferred to consumer applications
- Scripting/language bindings — out of scope for foundation

## Context

**Technical environment:**
- Windows-first development with MSVC, Clang support via clang-cl
- Linux/macOS via GCC/Clang with Ninja build generator
- Vulkan SDK 1.4.341.1 for graphics rendering
- SDL3 3.4.8 for windowing, input, and audio
- ImGui 1.92.7 for immediate mode UI
- CMake 3.20+ build system with find_package > FetchContent dependency resolution

**Architecture:**
- Subsystem composition with central Application orchestrator
- Strict initialization/shutdown ordering enforced by Application class
- Single-threaded rendering (Vulkan/ImGui on main thread)
- Background worker pool via TaskManager with std::jthread
- Thread-safe logger with ring buffer

**Key Decisions:**

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| SDL3 for windowing/input | Modern API, better than SDL2 for new projects | ✓ Good |
| Vulkan over OpenGL/DirectX | Cross-platform, future-proof, performant | ✓ Good |
| ImGui for UI | Immediate mode fits foundation pattern, easy to integrate | ✓ Good |
| Value members over pointers in Application | RAII cleanup, no null checks, cleaner lifecycle | ✓ Good |
| find_package > FetchContent | Prefer installed SDKs, fallback to git fetch | ✓ Good |
| C++20 standard | Modern features (std::jthread, concepts, ranges) | ✓ Good |

## Constraints

- **Platform**: Windows primary (MSVC), Linux/macOS secondary (GCC/Clang)
- **C++ Standard**: C++20 required
- **Build System**: CMake 3.20+ with Ninja generator
- **Rendering**: Single-threaded Vulkan/ImGui on main thread
- **Output**: Centralized in out/ directory (gitignored)

---
*Last updated: 2026-05-12 after initialization*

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
