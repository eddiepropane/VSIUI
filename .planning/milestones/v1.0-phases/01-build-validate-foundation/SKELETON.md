# SKELETON.md — gui-test-app Walking Skeleton

## Phase 1: Build & Validate Foundation

**Date:** 2026-05-12
**Platform:** Windows (MSVC + Ninja)

## Architectural Decisions

### Build System
- **CMake 3.20+** with Ninja generator
- **Output layout:** `build/${CMAKE_BUILD_TYPE}/` with subdirs `bin/`, `lib/`
- **C++20 standard** required (`CMAKE_CXX_STANDARD 20`)

### Compiler
- **Primary:** MSVC (cl.exe) with `/W4` warning level, `/utf-8`, `/EHsc`
- **Secondary:** Clang (clang-cl.exe) with lld-link.exe linker
- **Debug:** `/Od /Zi`, `_DEBUG` defined
- **Release:** `/O2 /Zi`, `NDEBUG` defined

### Dependency Resolution
- **Pattern:** `find_package` > `FetchContent` fallback (AGENTS.md convention)
- **SDL3:** 3.4.8 (find_package > FetchContent)
- **Vulkan SDK:** 1.4.341.1 (find_package > FetchContent headers)
- **ImGui:** 1.92.7 (find_package > FetchContent with custom target setup)
- **nlohmann/json:** v3.11.3 (find_package > FetchContent)

### Architecture
- **Subsystem composition** with central `Application` orchestrator class
- **Single-threaded rendering** — all Vulkan/ImGui calls on main thread
- **Background worker pool** via TaskManager with single `std::jthread`
- **Thread-safe logger** with ring buffer (max 1000 messages, mutex-protected)
- **Strict initialization order** enforced by Application class:
  1. TaskManager → 2. Config → 3. SDL3 → 4. AudioManager → 5. Window →
  6. VulkanContext → 7. Surface+Swapchain → 8. ImGui → 9. InputManager → 10. Tray

### Output Layout (Fixed per D-01)
```
build/
  Debug/
    bin/    — gui-test-app.exe, SDL3.dll
    lib/    — static libraries
  Release/
    bin/    — gui-test-app.exe, SDL3.dll
    lib/    — static libraries
```

### Rendering
- **Vulkan** with mailbox presentation mode (VRR-optimized)
- **ImGui** Vulkan backend with dark theme + glassmorphism styling
- **Swapchain** rebuild on window resize (exception-safe)
- **Frame pacing** with VRR-aware FPS capping (targetFPS = refreshRate - 3)

## Walking Skeleton Tasks

### Task 1: Fix CMake Output Directories
- **File:** `CMakeLists.txt` (lines 21-29)
- **Issue:** Conflicting output directory definitions (`out/` vs `build/`)
- **Fix:** Remove `out/` definitions, use `build/${CMAKE_BUILD_TYPE}/` consistently

### Task 2: Add VulkanContext::GetMinImageCount()
- **Files:** `src/core/vulkan.hpp`, `src/core/vulkan.cpp`, `src/core/imgui_wrapper.cpp`
- **Issue:** MinImageCount hardcoded to 2 in imgui_wrapper.cpp (line 85)
- **Fix:** Add getter to VulkanContext, use `vulkanCtx.GetMinImageCount()` in imgui_wrapper.cpp

### Task 3: Fix Audio Init Error Handling
- **File:** `src/core/application.cpp`
- **Issue:** `m_audioManager.Initialize()` return value not checked (line 80)
- **Fix:** Check return value, log warning if unavailable (audio is optional)

### Task 4: Build Validation
- **Debug build:** `cmake --build . --config Debug`
- **Release build:** `cmake --build . --config Release`
- **Verify:** Executable exists in `build/<CONFIG>/bin/`, SDL3.dll copied to output

### Task 5: Runtime Validation
- **Run:** `build\Debug\bin\gui-test-app.exe`
- **Verify:** ImGui window renders, no crashes on resize, all subsystems operational

## Decisions Locked for Subsequent Phases

These decisions are LOCKED for Phase 1 and must not be renegotiated:

| Decision | Value | Rationale |
|----------|-------|-----------|
| Output layout | `build/${CMAKE_BUILD_TYPE}/` | Per D-01, confirmed working |
| MinImageCount | VulkanContext getter | Per D-03, eliminates hardcoded value |
| Audio init | Warning on failure | Audio is optional for foundation |
| Platform | Windows primary (MSVC + Ninja) | Per AGENTS.md, Phase 1 scope |

---
*Skeleton created: 2026-05-12*
