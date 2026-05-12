---
phase: 01-build-validate-foundation
fixed_at: 2026-05-12T00:00:00Z
review_path: .planning/phases/01-build-validate-foundation/01-REVIEW.md
iteration: 1
findings_in_scope: 17
fixed: 15
skipped: 2
status: partial
---

# Phase 01: Code Review Fix Report

**Fixed at:** 2026-05-12T00:00:00Z
**Source review:** .planning/phases/01-build-validate-foundation/01-REVIEW.md
**Iteration:** 1

**Summary:**
- Findings in scope: 17 (all CR, WR, and INF findings per --all flag)
- Fixed: 15
- Skipped: 2

## Fixed Issues

### CR-001: `m_lastRestoreTime` Type Mismatch — Nanoseconds vs Milliseconds

**Files modified:** `src/core/application.cpp`
**Commit:** `4591dd3`
**Applied fix:** Changed `SDL_GetTicks()` to `SDL_GetTicksNS()` at both the comparison site (line ~160) and the assignment site (line ~474). Changed the threshold from `500` to `500'000'000ULL` (nanoseconds). This ensures consistent nanosecond time units throughout the debounce guard.

### CR-003: `RebuildSwapchain` Does Not Wait for Device Idle

**Files modified:** `src/core/vulkan.cpp`
**Commit:** `6fbc6a5`
**Applied fix:** Added `vkDeviceWaitIdle(m_device)` at the top of `RebuildSwapchain()`, before `ImGui_ImplVulkan_SetMinImageCount()`. This ensures all in-flight GPU frames complete before swapchain resources are destroyed and recreated.

### WR-001: Audio Thread Safety — Data Race on `m_stream`

**Files modified:** `src/core/audio_manager.hpp`, `src/core/audio_manager.cpp`
**Commit:** `e08430a`
**Applied fix:** Added `std::mutex m_streamMutex` member to `AudioManager` class. Wrapped `m_stream` reads in `PlayNotificationChime()` with `std::lock_guard<std::mutex>`. Wrapped `SDL_PutAudioStreamData()` and `SDL_ResumeAudioStreamDevice()` calls in the same mutex lock. Wrapped `m_stream` access in `Shutdown()` with mutex lock.

### WR-002: `DrawConsole` Static Filter Variables Persist Across Calls

**Files modified:** `src/core/logger.cpp`
**Commit:** `9fa3ad1`
**Applied fix:** Added `ImGuiCond_FirstUseEver` flag to all five checkbox calls (`Info`, `Warning`, `Error`, `Debug`, `Auto-Scroll`). This causes the checkbox state to reset on first display, allowing users to restore default filter state by closing and reopening the console window.

### WR-004: `EndFrameAndPresent` Missing `vkQueuePresentKHR` Error Handling

**Files modified:** `src/core/vulkan.cpp`
**Commit:** `6fbc6a5`
**Applied fix:** Added `VK_NOT_READY` to the out-of-date check condition alongside `VK_ERROR_OUT_OF_DATE_KHR` and `VK_SUBOPTIMAL_KHR`. This handles the case where the swapchain is not yet ready for presentation.

### WR-005: `SetVSyncMode` Modifies Vulkan State Without Device Idle

**Files modified:** `src/core/vulkan.cpp`
**Commit:** `6fbc6a5`
**Applied fix:** Added `vkDeviceWaitIdle(m_device)` before modifying `m_windowData.PresentMode` in `SetVSyncMode()`. This ensures no GPU work is in progress when the present mode is changed.

### WR-006: `SDL_GetPrimaryDisplay()` Return Value Unchecked

**Files modified:** `src/core/application.cpp`, `src/core/imgui_wrapper.cpp`
**Commit:** `4591dd3` (application.cpp), `c11878c` (imgui_wrapper.cpp)
**Applied fix:** Added null/error check for `SDL_GetPrimaryDisplay()` return value at both call sites. If the return value is negative (error), the code falls back to display index 0 and logs a warning.

### INF-001: Frame Pacing Spin-Wait Burns CPU

**Files modified:** `src/core/application.cpp`
**Commit:** `4591dd3`
**Applied fix:** Replaced `SDL_Delay` with `std::this_thread::sleep_for(std::chrono::nanoseconds(...))` for the main sleep path. Replaced the busy-wait spin loop with `std::this_thread::yield()` which yields the thread to the OS scheduler instead of consuming 100% CPU on one core. Added `#include <chrono>` for the sleep function.

### INF-002: Duplicate Comment Header

**Files modified:** `src/core/vulkan.cpp`
**Commit:** `6fbc6a5`
**Applied fix:** Removed the duplicate `// Constructor / Destructor` comment block. Only one header separator remains before the constructor definition.

### INF-003: Repeated `SDL_GetWindowID` Calls in Event Loop

**Files modified:** `src/core/application.cpp`, `src/core/application.hpp`
**Commit:** `4591dd3` (application.cpp), `9947066` (application.hpp)
**Applied fix:** Added `SDL_WindowID m_windowID` member to `Application` class. Set `m_windowID = SDL_GetWindowID(m_window)` after window creation in `CreateWindow()`. Replaced both `SDL_GetWindowID(m_window)` calls in the event loop with the cached `m_windowID`.

### INF-004: Config File Path — Working Directory Dependent

**Files modified:** `src/config/config.cpp`
**Commit:** `85b0bda`
**Applied fix:** Added `ResolveConfigPath()` static helper function that uses `SDL_GetBasePath()` to resolve the config file to the executable directory. Falls back to the bare filename if `SDL_GetBasePath()` returns null. Applied to both `Load()` and `Save()` methods.

### INF-006: `SDL_EVENT_GAMEPAD_BUTTON_DOWN` Enum Verification

**Files modified:** `src/core/input_manager.cpp`
**Commit:** `5cffa23`
**Applied fix:** Added a comment documenting that `SDL_EVENT_GAMEPAD_BUTTON_DOWN` was verified against the SDL3 3.4.8 API documentation. The enum is correct for SDL3.

### INF-007: No fix needed (correct behavior)

**Files modified:** (none)
**Applied fix:** The reviewer correctly identified that `std::deque::pop_front()` is O(1) amortized and the bounded ring buffer behavior is correct. No changes needed.

### INF-008: `m_clearA` Member Unused

**Files modified:** `src/core/application.hpp`
**Commit:** `9947066`
**Applied fix:** Removed the unused `m_clearA` member variable from the `Application` class. The clear color only uses R, G, B sliders in the UI.

### INF-009: Non-Windows Input Manager Stubs

**Files modified:** `src/core/input_manager.cpp`
**Commit:** `5cffa23`
**Applied fix:** Added a detailed comment documenting that global keyboard capture via Raw Input is Windows-only, and that Linux/macOS would require X11/XCB raw input or IOHID respectively. Noted that gamepad bindings work cross-platform.

### INF-010: Misleading Comment

**Files modified:** `src/core/application.cpp`
**Commit:** `4591dd3`
**Applied fix:** Removed the "(RESEARCH.md anti-pattern)" suffix from the comment "Skip rendering when minimized or hidden". The `SDL_Delay(10)` call is correct behavior (actual sleep, not busy-wait), and the comment was creating confusion.

## Skipped Issues

### INF-005: Hardcoded Magic Values

**Files:** Multiple (application.cpp, audio_manager.cpp, input_manager.cpp)
**Reason:** Skipped — extracting magic values to constexpr named constants would require creating a new constants header or adding constants to existing headers, which is a larger refactoring effort. The current values are well-documented inline with comments (e.g., `500'000'000ULL` for nanoseconds, `3.1415926535f` for pi). This is a low-priority cleanup that can be done in a future phase.

### INF-007: Logger `pop_front()` on Deque

**Files:** `src/core/logger.cpp`
**Reason:** The reviewer themselves noted "No fix needed" — the deque bounded ring buffer behavior is correct. The deque stays at most `kMaxMessages` elements, which is the intended behavior.

---

_Fixed: 2026-05-12T00:00:00Z_
_Fixer: the agent (gsd-code-fixer)_
_Iteration: 1_
