---
focus: quality
last_mapped: 2026-05-12
---

# Testing

## Current State

**No automated tests exist.** The codebase has no test directory, no test framework integration, and no test source files.

## Test Infrastructure

### CTest Integration

`CMakePresets.json` defines test presets for all three compilers:
- `MSVC-release` → uses `MSVC-release` configure preset
- `Clang-release` → uses `Clang-release` configure preset
- `GCC-release` → uses `GCC-release` configure preset

However, no `enable_testing()` or `add_test()` calls exist in any CMakeLists.txt file.

### Build System Test Support

- `CMakePresets.json` includes `"testPresets"` section (configured but unused)
- No test targets defined in `CMakeLists.txt` or `src/CMakeLists.txt`
- No test-related CMake modules included

## Recommended Testing Approach

### Unit Testing (Recommended: Google Test or Catch2)

| Component | Test Focus |
|-----------|-----------|
| `Config` | JSON load/save round-trip, missing file handling, invalid JSON, type validation |
| `Logger` | Thread safety, ring buffer overflow, message filtering |
| `TaskManager` | Task execution, future return, stop_token cancellation, exception handling |
| `AudioManager` | Sample generation, envelope calculation, stream buffering |

### Integration Testing

| Scenario | Test Focus |
|----------|-----------|
| Application lifecycle | Initialize → Run (short) → Shutdown without crashes |
| Swapchain rebuild | Window resize triggers swapchain rebuild correctly |
| Config persistence | Settings round-trip through JSON file |
| Input bindings | Key/gamepad bindings trigger correct callbacks |

### Manual Testing Checklist

| Area | Checklist Items |
|------|----------------|
| Window | HiDPI scaling, resize, minimize, close, tray restore |
| Rendering | Vsync modes (FIFO/Mailbox/Immediate), FPS capping, VRR optimal |
| Input | Raw keyboard capture, gamepad buttons, global hotkeys |
| Audio | Notification chime on minimize/close |
| Config | First-run (no file), save, reload, invalid JSON |
| Cross-compiler | MSVC, Clang, GCC build and run |

## Test File Locations (Recommended)

```
test/
├── CMakeLists.txt          # Test target configuration
├── config/
│   └── config_test.cpp     # Config load/save tests
├── core/
│   ├── logger_test.cpp     # Logger thread-safety tests
│   ├── task_manager_test.cpp # Task queue tests
│   └── audio_manager_test.cpp # Audio synthesis tests
└── integration/
    └── application_test.cpp # Lifecycle tests
```

## Test Framework Recommendation

**Catch2** is recommended for this codebase because:
- Header-only (no build step needed)
- Simple assertions with section-based test organization
- Good CMake integration via `Catch2::Catch2WithMain` target
- Compatible with C++20 features used in the project

**Google Test** is an alternative:
- More mature assertion macros
- Better mocking support (via Google Mock)
- Requires separate build or FetchContent
