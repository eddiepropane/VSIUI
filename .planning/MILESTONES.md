# Milestones — VSIUI (Vulkan-SDL3-ImGui UI)

## v1.0 Build & Validate Foundation

**Shipped:** 2026-05-12
**Phases:** 1 | **Plans:** 3 | **Tasks:** 9
**Git range:** 926a8d6 → 53d5462 (13 commits)
**Files changed:** 18 | **LOC:** +1,471 / -14

**Delivered:** VSIUI — Stable GUI foundation with Vulkan rendering, ImGui UI, and multi-threaded architecture — all subsystems verified operational on Windows (MSVC).

**Key accomplishments:**
- Fixed CMake output directory conflicts and established centralized `build/${CONFIG}/` layout
- Verified Debug (3.8MB) and Release (1.3MB) x64 builds — zero link errors, SDL3.dll auto-copied
- Application launches with Vulkan-rendered ImGui window: "Hello, world!", Demo Window, Debug Console, framerate counter
- Window resize triggers swapchain rebuild without crash — UI remains functional
- All subsystems verified: system tray, audio chimes, config persistence, logger console, background task queue

**Known gaps:**
- BUILD-03, BUILD-04 (Linux/macOS builds) deferred to v2
- RENDER-01, RENDER-03 claimed via runtime validation but not explicitly verified

**Archive:** [milestones/v1.0-ROADMAP.md](milestones/v1.0-ROADMAP.md) | [milestones/v1.0-REQUIREMENTS.md](milestones/v1.0-REQUIREMENTS.md)

---
*Milestones created: 2026-05-12*
