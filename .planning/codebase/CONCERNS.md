---
focus: concerns
last_mapped: 2026-05-12
---

# Concerns

## Technical Debt

### 1. Hardcoded Magic Values

Several magic values are scattered across the codebase without named constants:

| Location | Value | Context |
|----------|-------|---------|
| `src/core/application.cpp:185` | `2'000'000ULL` | Frame pacing sleep threshold |
| `src/core/application.cpp:185` | `1'000'000ULL` | Nanosecond conversion divisor |
| `src/core/application.cpp:324` | `3.0f` | VRR optimal FPS buffer |
| `src/core/audio_manager.cpp:103` | `3.1415926535f` | Pi approximation |
| `src/core/input_manager.cpp:113` | `0x79` | Hardcoded VK_F10 virtual key |
| `src/core/application.cpp:429` | `32` | Tray icon surface dimensions |

**Recommendation:** Extract to `constexpr` or `static const` named constants.

### 2. Duplicate Display Scale Queries

`SDL_GetPrimaryDisplay()` and `SDL_GetDisplayContentScale()` are called in multiple places:
- `src/core/application.cpp:33-34` (window creation)
- `src/core/imgui_wrapper.cpp:63-64` (ImGui style scaling)

**Risk:** If display scale changes at runtime, values could diverge.

### 3. Config File Path

Config file is saved/loaded with bare filename `"config.json"` — no path resolution:
- `src/core/application.cpp:70` — `m_config.Load("config.json")`
- `src/core/application.cpp:347` — `m_config.Save("config.json")`

**Risk:** Depends on working directory; may fail when run from different locations.

## Potential Issues

### 1. Frame Pacing Spin-Wait

`src/core/application.cpp:187-189` contains a busy-wait loop:
```cpp
while (SDL_GetTicksNS() - m_lastFrameTimeNs < targetDurationNs) {
    // spin
}
```

**Risk:** Consumes 100% CPU on one core while spinning. Should use a condition variable or sleep-based approach.

### 2. Audio Thread Safety

`AudioManager::PlayNotificationChime()` accesses `m_stream` without synchronization:
- `src/core/audio_manager.cpp:60` — reads `m_stream` and `m_initialized`
- `src/core/audio_manager.cpp:108` — writes via `SDL_PutAudioStreamData`

**Risk:** If called from worker thread while `Shutdown()` runs on main thread, data race on `m_stream`.

### 3. TaskManager Exception Leak

`src/core/task_manager.cpp:67-72` catches exceptions in worker thread and logs them, but the exception is swallowed:

```cpp
try {
    task();
} catch (...) {
    Logger::Error("TaskManager: Uncaught exception in worker task");
}
```

**Risk:** Task caller receives a `std::future` that will never be satisfied (no result set). The `packaged_task` result is lost.

### 4. Vulkan Debug Callback Cast

`src/core/vulkan.cpp:85` uses a C-style function pointer cast:
```cpp
auto f_vkCreateDebugReportCallbackEXT = (PFN_vkCreateDebugReportCallbackEXT)
    vkGetInstanceProcAddr(m_instance, "vkCreateDebugReportCallbackEXT");
```

**Risk:** C-style cast bypasses type checking. Should use `reinterpret_cast`.

### 5. Raw Input Buffer Overflow Protection

`src/core/input_manager.cpp:66` has a simple size check:
```cpp
if (dwSize > sizeof(buffer)) return;
```

**Risk:** No error logging if buffer is too small; silently drops input.

## Security Considerations

| Concern | Status | Location |
|---------|--------|----------|
| Config file permissions | Not addressed | `src/config/config.cpp` — file opened with default permissions |
| Input validation | Minimal | `src/core/input_manager.cpp` — no sanitization of raw input data |
| Vulkan error exposure | Low risk | Error messages contain Vulkan result codes but no sensitive data |

## Performance Concerns

| Area | Concern | Location |
|------|---------|----------|
| Logger | String allocation per log message | `src/core/logger.cpp:14` — `push_back` creates new string |
| Audio synthesis | Per-frame sample allocation | `src/core/audio_manager.cpp:72` — `std::vector<float>` allocated per chime |
| Config loading | Full file parse on every load | `src/core/config.cpp:19` — `file >> j` parses entire JSON |
| Frame pacing | Spin-wait burns CPU | `src/core/application.cpp:187` |

## Fragile Areas

### 1. Vulkan Swapchain Rebuild

`src/core/vulkan.cpp:251-261` — Swapchain rebuild path is complex with multiple state updates. Race conditions possible if rebuild is triggered during frame rendering.

### 2. ImGui/Vulkan Backend Synchronization

`src/core/imgui_wrapper.cpp:146-153` — Shutdown waits for device idle before destroying Vulkan resources. If another thread is still submitting commands, this could cause undefined behavior.

### 3. Window Resize During Frame

`src/core/application.cpp:211-227` — Resize handling during `ProcessFrame()` could conflict with in-flight Vulkan frames. The `NeedsRebuild()` flag helps but doesn't prevent all races.

### 4. Cross-Platform Input Stubs

`src/core/input_manager.cpp:91-106` — Non-Windows stubs are empty implementations. Global keyboard capture is completely unavailable on Linux/macOS with no fallback.

## Known Limitations

1. **Single worker thread** — TaskManager uses one jthread; no thread pool scaling
2. **No Vulkan validation layers** — Debug callback only uses `VK_DEBUG_REPORT_*` (deprecated API); no `VK_EXT_debug_utils` integration
3. **No font loading** — Only default ImGui font is loaded; no custom fonts
4. **No multi-monitor Vulkan** — Surface created from primary window only
5. **No Vulkan memory allocation customization** — Uses ImGui_ImplVulkan defaults
