---
focus: quality
last_mapped: 2026-05-12
---

# Conventions

## Code Style

### Naming Conventions

| Element | Convention | Example |
|---------|-----------|---------|
| Classes | PascalCase | `Application`, `VulkanContext`, `TaskManager` |
| Functions/Methods | PascalCase | `Initialize()`, `ProcessFrame()`, `Shutdown()` |
| Variables | camelCase | `deviceId`, `frameCount`, `m_width` |
| Private members | `m_` prefix | `m_window`, `m_vulkan`, `m_config` |
| Static members | `s_` prefix | `s_messages`, `s_mutex` |
| Constants | `kCamelCase` | `kMaxMessages`, `kQueuePriority` |
| Enums | PascalCase with PascalCase values | `LogLevel` / `Info`, `Warning`, `Error`, `Debug` |
| Enums (struct) | PascalCase | `LogLevel`, `LogMessage` |
| Namespace | `app` | All application code |
| Macros/Defines | UPPER_SNAKE_CASE | `_DEBUG`, `NDEBUG`, `_WIN32` |

### Include Order

1. System/standard library headers (`<iostream>`, `<vector>`, `<string>`)
2. External library headers (`<SDL3/SDL.h>`, `<imgui.h>`)
3. Project headers (`"core/application.hpp"`, `"vulkan.hpp"`)
4. Grouped with blank lines between categories

### Header Guards

- `#pragma once` used exclusively (no include guards)

### Formatting

- **Indentation:** 4 spaces (consistent throughout)
- **Braces:** Allman style for class/namespace, K&R for control flow
- **Line width:** ~120 characters (CMake files), ~100 characters (source)
- **Spacing:** Spaces around operators, no spaces after/before parentheses in function calls

## C++20 Features Used

| Feature | File | Usage |
|---------|------|-------|
| `std::format` | `src/core/vulkan.hpp:24` | Vulkan error message formatting |
| `std::jthread` | `src/core/task_manager.hpp:59` | Background worker thread with stop_token |
| `std::stop_token` | `src/core/task_manager.cpp:40` | Cooperative thread cancellation |
| `std::future` / `std::packaged_task` | `src/core/task_manager.hpp:36-53` | Async task return semantics |
| `[[maybe_unused]]` | `src/core/application.cpp:410` | Suppress unused parameter warnings |
| `std::invoke_result_t` | `src/core/task_manager.hpp:36` | Template return type deduction |
| `std::bind` | `src/core/task_manager.hpp:41` | Lambda argument forwarding |
| `std::atomic` | `src/core/task_manager.hpp:63` | Thread-safe initialized flag |
| `std::unique_ptr` | `src/core/task_manager.hpp:59` | Ownership of worker thread |
| `std::condition_variable` | `src/core/task_manager.hpp:62` | Worker thread notification |

## Error Handling

### Exception-Based Errors

- `std::runtime_error` thrown for Vulkan failures (`VulkanError::ThrowIfFailed`)
- `Initialize()` returns `bool` for recoverable failures (window creation, swapchain)
- `Run()` returns `int` exit code (0 = success, non-zero = error)

### Logger Error Routing

- **Error level:** Written to `std::cerr` with `[ERR]` prefix
- **Other levels:** Written to `std::cout` with `[INFO]`, `[WARN]`, `[DBG]` prefixes
- **Worker tasks:** Try-catch with `Logger::Error()` for uncaught exceptions

### RAII Patterns

- All subsystems use RAII: constructors initialize, destructors call `Shutdown()`
- Non-copyable, non-movable classes (VulkanContext, ImGuiContext, TaskManager)
- `std::lock_guard` / `std::unique_lock` for mutex protection
- `std::unique_ptr` for owned resources (worker thread)

## Thread Safety

| Component | Mechanism | Thread-Safe |
|-----------|-----------|-------------|
| Logger | `std::mutex` + `std::lock_guard` | Yes (static methods) |
| TaskManager | `std::mutex` + `std::condition_variable` | Yes (task queue) |
| AudioManager | `std::atomic<bool>` initialized flag | Partial (single-threaded access) |
| InputManager | No synchronization | No (main thread only) |
| Config | No synchronization | No (loaded on main thread) |

## Code Organization Patterns

### Subsystem Pattern

Each subsystem follows a consistent pattern:
1. Header declares class with `m_` prefixed private members
2. Constructor initializes to safe defaults
3. Destructor calls `Shutdown()`
4. `Initialize()` method for external resource acquisition
5. `Shutdown()` method for explicit cleanup in reverse order
6. Non-copyable/non-movable (deleted copy/move constructors and operators)

### Application Class Pattern

The `Application` class acts as a **facade** coordinating all subsystems:
- Owns subsystems as value members (not pointers)
- Strict initialization/shutdown ordering
- Main loop delegates to subsystems
- Tray logic with SDL3 tray API callbacks

## Build Conventions

- Explicit source file listing (no `GLOB_RECURSE`)
- CMake modules for each dependency with find_package > FetchContent pattern
- Post-build custom command for runtime DLL copying
- Multi-compiler support via CMakePresets.json
