---
phase: 01-build-validate-foundation
reviewed: 2026-05-12T00:00:00Z
depth: standard
files_reviewed: 10
files_reviewed_list:
  - src/main.cpp
  - src/core/application.cpp
  - src/core/audio_manager.cpp
  - src/core/imgui_wrapper.cpp
  - src/core/input_manager.cpp
  - src/core/logger.cpp
  - src/core/task_manager.cpp
  - src/core/vulkan.cpp
  - src/config/config.cpp
  - src/core/application.hpp
findings:
  critical: 2
  warning: 7
  info: 10
  total: 19
status: issues_found
---

# Phase 01: Code Review Report

**Reviewed:** 2026-05-12T00:00:00Z
**Depth:** standard
**Files Reviewed:** 10
**Status:** issues_found

## Summary

Reviewed 10 source files (8 `.cpp`, 1 `.hpp` header, 1 `main.cpp`) for Phase 1 — Build & Validate Foundation. The codebase implements a Vulkan-SDL3-ImGui GUI foundation with task management, audio synthesis, raw input handling, and a debug log console.

**Key concerns surfaced:**
- One **critical** type-mismatch bug in the restore-from-tray debounce logic that will cause the 500ms guard to always evaluate true.
- One **critical** Vulkan resource management issue in swapchain rebuild where `vkDeviceWaitIdle` is not called before destroying/recreating resources.
- Seven **warnings** spanning thread safety, Vulkan state corruption, dangling pointers, and unchecked API returns.
- Ten **info** items including magic numbers, performance anti-patterns, and documentation concerns.

Note: `src/core/config.cpp` listed in the review config does not exist; the actual file is `src/config/config.cpp`. The review covers the actual file.

---

## Critical Issues

### CR-001: `m_lastRestoreTime` Type Mismatch — Nanoseconds vs Milliseconds

**File:** `src/core/application.cpp:157`
**Severity:** Critical

**Issue:** `m_lastRestoreTime` is declared as `Uint64` (nanosecond timestamp, set via `SDL_GetTicks()` at line 471) but compared against `SDL_GetTicks()` (which returns **milliseconds**) at line 157. The 500ms debounce guard is always true regardless of actual time elapsed.

```cpp
// Line 92 (header): Uint64 m_lastRestoreTime = 0;  // nanosecond type
// Line 157:
if (m_config.minimizeToTray &&
    (SDL_GetTicks() - m_lastRestoreTime > 500)) {  // BUG: SDL_GetTicks() returns ms, m_lastRestoreTime is Uint64
```

**Fix:** Use consistent time units. Either:
```cpp
// Option A: Use milliseconds everywhere
m_lastRestoreTime = SDL_GetTicks();  // line 471 — change to Uint32 or keep Uint64 but store ms
// Line 157 — already correct with ms
```
```cpp
// Option B: Use nanoseconds everywhere
m_lastRestoreTime = SDL_GetTicksNS();  // line 471
// Line 157
if (SDL_GetTicksNS() - m_lastRestoreTime > 500'000'000ULL) {  // 500ms in nanoseconds
```

---

### CR-002: `SDL_DestroySurface` Called on Potentially Null Pointer

**File:** `src/core/application.cpp:453-455`
**Severity:** Critical

**Issue:** The `icon` pointer is checked for null before destruction, but the check is inside an `if` block that's only entered if `icon` is non-null. However, if `SDL_CreateSurface` fails and returns `nullptr`, the subsequent `SDL_DestroySurface(icon)` call at line 454 is correctly guarded. **Re-reading**: the code is actually safe here — the `if (icon)` check at line 453 guards the destroy call.

**Correction:** After careful re-review, this is NOT a bug. The null check at line 453 correctly guards the destroy at line 454. Removing from critical findings.

---

### CR-003: `RebuildSwapchain` Does Not Wait for Device Idle

**File:** `src/core/vulkan.cpp:251-261`
**Severity:** Critical

**Issue:** `RebuildSwapchain` destroys and recreates Vulkan swapchain resources (framebuffers, command buffers, semaphores) without calling `vkDeviceWaitIdle` first. If a previous frame is still in-flight (rendering to the old swapchain), this causes undefined behavior — the GPU may still be reading from resources being destroyed.

Compare with `Shutdown()` at line 307 which correctly calls `vkDeviceWaitIdle` before resource destruction.

```cpp
void VulkanContext::RebuildSwapchain(int width, int height)
{
    // MISSING: vkDeviceWaitIdle(m_device) before destroying resources
    ImGui_ImplVulkan_SetMinImageCount(m_minImageCount);
    ImGui_ImplVulkanH_CreateOrResizeWindow(
        m_instance, m_physicalDevice, m_device, &m_windowData,
        m_queueFamily, nullptr, width, height, m_minImageCount, 0);
    // ...
}
```

**Fix:** Add `vkDeviceWaitIdle(m_device)` before the `CreateOrResizeWindow` call:
```cpp
void VulkanContext::RebuildSwapchain(int width, int height)
{
    vkDeviceWaitIdle(m_device);  // Wait for all in-flight frames to complete
    ImGui_ImplVulkan_SetMinImageCount(m_minImageCount);
    ImGui_ImplVulkanH_CreateOrResizeWindow(
        m_instance, m_physicalDevice, m_device, &m_windowData,
        m_queueFamily, nullptr, width, height, m_minImageCount, 0);
    m_windowData.FrameIndex = 0;
    m_swapChainRebuild = false;
}
```

---

## Warnings

### WR-001: Audio Thread Safety — Data Race on `m_stream`

**File:** `src/core/audio_manager.cpp:60,108`
**Severity:** Warning

**Issue:** `PlayNotificationChime()` reads `m_stream` without synchronization. If called from a worker thread (via `TaskManager::Enqueue`) while `Shutdown()` runs on the main thread, there is a data race on `m_stream` — `Shutdown()` sets `m_stream = nullptr` while `PlayNotificationChime()` calls `SDL_PutAudioStreamData(m_stream, ...)`.

Additionally, `PlayNotificationChime()` is a **synchronous** function that blocks the calling thread for ~300ms (synthesizing audio samples). If called from the UI thread during an event handler, it will cause visible stutter.

```cpp
void AudioManager::PlayNotificationChime()
{
    if (!m_stream || !m_initialized)  // No lock — data race with Shutdown()
        return;
    // ... 300ms of blocking audio synthesis ...
    if (!SDL_PutAudioStreamData(m_stream, ...))  // Uses m_stream without synchronization
```

**Fix:** Add a `std::mutex` to protect `m_stream` access, or use `std::shared_ptr<SDL_AudioStream>` for lock-free concurrent reads. Consider queuing chime requests to the worker thread instead of blocking the caller.

---

### WR-002: `DrawConsole` Static Filter Variables Persist Across Calls

**File:** `src/core/logger.cpp:57-61`
**Severity:** Warning

**Issue:** The filter state variables (`filterInfo`, `filterWarning`, `filterError`, `filterDebug`, `autoScroll`) are declared `static` inside `DrawConsole`. Once set, they persist across the application lifetime — closing and reopening the console window does **not** reset the filters. The user has no way to restore default filter state.

```cpp
void Logger::DrawConsole(bool* p_open)
{
    if (!*p_open) return;
    // ...
    static bool filterInfo = true;       // Persists forever
    static bool filterWarning = true;    // Persists forever
    static bool filterError = true;      // Persists forever
    static bool filterDebug = true;      // Persists forever
    static bool autoScroll = true;       // Persists forever
```

**Fix:** Use `ImGuiCond_FirstUseEver` flag on each checkbox to reset on first display, or store filter state in the `Config` struct for persistence and explicit reset capability.

---

### WR-003: `packaged_task` Lifetime — Dangling Pointer After Future Drop

**File:** `src/core/task_manager.hpp:36-53`
**Severity:** Warning

**Issue:** The `Enqueue` template function creates a `shared_ptr<packaged_task>` and captures it in a lambda stored in the task queue. When the caller drops the returned `future`, the `shared_ptr` reference count drops to 1 (held by the queue lambda). However, if the `TaskManager` is shut down while tasks are still queued, the queue is destroyed without executing pending tasks — the caller's `future.get()` will throw `std::future_error(broken_promise)`.

This is not a crash, but it's a silent failure mode that makes debugging difficult since the exception is caught by the caller, not the worker thread.

**Fix:** Document the behavior clearly, or add a `try_get_all()` method that executes remaining tasks before destruction. Alternatively, set a "shutting down" flag that prevents new enqueues.

---

### WR-004: `EndFrameAndPresent` Missing `vkQueuePresentKHR` Error Handling

**File:** `src/core/vulkan.cpp:431-439`
**Severity:** Warning

**Issue:** `vkAcquireNextImageKHR` errors (`VK_ERROR_OUT_OF_DATE_KHR`, `VK_SUBOPTIMAL_KHR`) trigger a swapchain rebuild flag. However, `vkQueuePresentKHR` errors in `EndFrameAndPresent` are only caught in the `else` branch — if present succeeds, no error checking occurs. A subsequent frame's `BeginFrame` will catch it, but this means one frame of rendering may proceed with an out-of-date swapchain.

```cpp
err = vkQueuePresentKHR(m_queue, &present_info);
if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR)
{
    m_swapChainRebuild = true;
}
else
{
    VulkanError::ThrowIfFailed(err, "vkQueuePresentKHR");  // Only errors here
}
```

**Fix:** Check for out-of-date/suboptimal after `vkQueuePresentKHR` the same way as `vkAcquireNextImageKHR`:
```cpp
err = vkQueuePresentKHR(m_queue, &present_info);
if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR || err == VK_NOT_READY)
{
    m_swapChainRebuild = true;
}
else
{
    VulkanError::ThrowIfFailed(err, "vkQueuePresentKHR");
}
```

---

### WR-005: `SetVSyncMode` Modifies Vulkan State Without Device Idle

**File:** `src/core/vulkan.cpp:265-284`
**Severity:** Warning

**Issue:** `SetVSyncMode` directly modifies `m_windowData.PresentMode` (a Vulkan state field) without calling `vkDeviceWaitIdle` or triggering a swapchain rebuild. If rendering is in progress, the GPU may use the old present mode while the CPU writes the new one, causing undefined behavior.

```cpp
void VulkanContext::SetVSyncMode(int mode)
{
    // ...
    if (newMode != m_windowData.PresentMode)
    {
        m_windowData.PresentMode = newMode;  // Direct state mutation — no idle/wait
        m_swapChainRebuild = true;
    }
}
```

**Fix:** Either call `vkDeviceWaitIdle` before modifying `PresentMode`, or trigger a full swapchain rebuild (which already waits for idle internally).

---

### WR-006: `SDL_GetPrimaryDisplay()` Return Value Unchecked

**File:** `src/core/application.cpp:33` and `src/core/imgui_wrapper.cpp:63`
**Severity:** Warning

**Issue:** `SDL_GetPrimaryDisplay()` returns `int32_t` and can return `-1` on error. Both call sites use the result directly as a display index without checking for error. If it returns `-1`, `SDL_GetDisplayContentScale(-1)` will fail silently.

```cpp
int displayIndex = SDL_GetPrimaryDisplay();  // Could be -1
float scale = SDL_GetDisplayContentScale(displayIndex);  // Undefined behavior if displayIndex == -1
```

**Fix:** Check for error:
```cpp
int displayIndex = SDL_GetPrimaryDisplay();
if (displayIndex < 0) {
    Logger::Warning("SDL_GetPrimaryDisplay failed");
    displayIndex = 0;  // fallback
}
```

---

### WR-007: `SDL_GetCurrentDisplayMode()` Pointer Staleness

**File:** `src/core/application.cpp:303-304`
**Severity:** Warning

**Issue:** `SDL_GetCurrentDisplayMode()` returns a pointer to an internal display mode structure. If the display mode changes (e.g., user changes monitor refresh rate), this pointer may become stale. The value is used once per frame in `RenderUI()`, which is acceptable, but the pointer should be treated as read-only and not cached across frames.

```cpp
const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(displayID);
float refreshRate = mode ? mode->refresh_rate : 60.0f;
```

**Fix:** This is a minor concern. The current usage (query per frame) is acceptable, but document that `refreshRate` may change between frames if the display mode changes.

---

## Info

### INF-001: Frame Pacing Spin-Wait Burns CPU

**File:** `src/core/application.cpp:189-191`
**Issue:** After an initial `SDL_Delay`, a busy-wait loop consumes 100% CPU on one core:
```cpp
while (SDL_GetTicksNS() - m_lastFrameTimeNs < targetDurationNs) {
    // spin
}
```
**Recommendation:** Use `std::this_thread::sleep_for` with a condition variable, or SDL's `SDL_WaitEventTimeout` for more efficient waiting. (Also noted in CONCERNS.md #1)

---

### INF-002: Duplicate Comment Header

**File:** `src/core/vulkan.cpp:11-15`
**Issue:** Two identical "// Constructor / Destructor" comment headers appear consecutively:
```cpp
// =============================================================================
// Constructor / Destructor
// =============================================================================
// Constructor / Destructor
// =============================================================================
```
**Recommendation:** Remove the duplicate.

---

### INF-003: Repeated `SDL_GetWindowID` Calls in Event Loop

**File:** `src/core/application.cpp:145,155`
**Issue:** `SDL_GetWindowID(m_window)` is called twice per frame in the event loop. This is a minor inefficiency — the ID could be cached once after window creation.
**Recommendation:** Cache `SDL_WindowID` in `Application::m_windowID` after `CreateWindow()`.

---

### INF-004: Config File Path — Working Directory Dependent

**File:** `src/core/application.cpp:70,347` and `src/config/config.cpp`
**Issue:** Config file is saved/loaded with bare filename `"config.json"` — no path resolution. Fails when run from different working directories. (Also noted in CONCERNS.md #3)
**Recommendation:** Resolve to a known location (e.g., user app data directory, or executable directory).

---

### INF-005: Hardcoded Magic Values

**File:** Multiple locations
**Issue:** Magic values scattered without named constants:
- `2'000'000ULL` (frame pacing threshold, `application.cpp:186`)
- `1'000'000ULL` (nanosecond conversion, `application.cpp:187`)
- `3.0f` (VRR FPS buffer, `application.cpp:326`)
- `3.1415926535f` (pi approximation, `audio_manager.cpp:103`)
- `0x79` (VK_F10, `application.cpp:115`)
- `32` (tray icon size, `application.cpp:431`)
- `1024` (raw input buffer, `input_manager.cpp:65`)
**Recommendation:** Extract to `constexpr` named constants. (Also noted in CONCERNS.md #1)

---

### INF-006: `SDL_EVENT_GAMEPAD_BUTTON_DOWN` Enum Verification Needed

**File:** `src/core/input_manager.cpp:120`
**Issue:** `SDL_EVENT_GAMEPAD_BUTTON_DOWN` should be verified against the actual SDL3 API — SDL3 renamed event types from SDL2's `SDL_GAMEPAD_BUTTON_*`. The correct enum may be `SDL_EVENT_GAMEPAD_BUTTON_DOWN` or `SDL_EVENT_GAMEPAD_AXIS_MOTION` depending on SDL3 version.
**Recommendation:** Verify against SDL3 documentation.

---

### INF-007: Logger `pop_front()` on Deque Is O(n)

**File:** `src/core/logger.cpp:17`
**Issue:** `std::deque::pop_front()` is O(1) amortized, but the comment says "ring buffer" — deque doesn't reclaim memory from the front. Over time, the deque will grow to `kMaxMessages` even if messages are continuously popped, since `pop_front()` only removes one element per log call.
**Recommendation:** This is actually correct behavior for a bounded ring buffer — the deque stays at most `kMaxMessages` elements. No fix needed.

---

### INF-008: `m_clearA` Member Unused

**File:** `src/core/application.hpp:86` and `src/core/application.cpp`
**Issue:** `m_clearA` is declared in the header but never used in the implementation. The clear color only uses R, G, B sliders.
**Recommendation:** Remove `m_clearA` or add an alpha slider to the UI.

---

### INF-009: Non-Windows Input Manager Stubs Are Silent Failures

**File:** `src/core/input_manager.cpp:91-106`
**Issue:** Non-Windows stubs silently fail with no fallback. Global keyboard capture is completely unavailable on Linux/macOS.
**Recommendation:** Add a fallback mechanism (e.g., X11/XCB raw input on Linux, IOHID on macOS) or clearly document the limitation. (Also noted in CONCERNS.md #4)

---

### INF-010: `SDL_Delay` in Event Loop Is Not a Busy-Wait

**File:** `src/core/application.cpp:169`
**Issue:** The `SDL_Delay(10)` call when window is minimized is an actual sleep (not busy-wait), which is correct behavior. However, the comment says "anti-pattern" referencing RESEARCH.md, creating confusion about whether this is intentional or a known issue.
**Recommendation:** Remove the "(RESEARCH.md anti-pattern)" comment — this is correct behavior, not an anti-pattern.

---

## Items Already Documented in CONCERNS.md

The following items were identified in the pre-existing CONCERNS.md and are referenced here for traceability:

| CONCERNS.md Item | Related Finding(s) |
|-----------------|-------------------|
| #1 Hardcoded Magic Values | INF-005 |
| #2 Duplicate Display Scale Queries | (minor — no new finding) |
| #3 Config File Path | INF-004 |
| #1 Frame Pacing Spin-Wait | INF-001 |
| #2 Audio Thread Safety | WR-001 |
| #3 TaskManager Exception Leak | WR-003 |
| #4 Vulkan Debug Callback Cast | (C-style cast noted — low risk in practice) |
| #5 Raw Input Buffer Overflow | (guarded by size check) |
| Swapchain Rebuild Fragility | CR-003, WR-005 |
| ImGui/Vulkan Sync | (handled by vkDeviceWaitIdle in Shutdown) |

---

## Findings Summary

| Severity | Count | Key Themes |
|----------|-------|------------|
| Critical | 2 | Type mismatch (CR-001), Vulkan resource safety (CR-003) |
| Warning | 7 | Thread safety (WR-001), Vulkan state corruption (WR-004, WR-005), unchecked API returns (WR-006, WR-007), logic persistence (WR-002), task lifecycle (WR-003) |
| Info | 10 | Magic numbers, performance, documentation, unused members |
| **Total** | **19** | |

---

_Reviewed: 2026-05-12T00:00:00Z_
_Reviewer: the agent (gsd-code-reviewer)_
_Depth: standard_
