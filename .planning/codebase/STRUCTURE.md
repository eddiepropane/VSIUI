---
focus: arch
last_mapped: 2026-05-12
---

# Structure

## Directory Layout

```
gui-test-app/
├── CMakeLists.txt              # Root CMake: targets, dependencies, post-build
├── CMakePresets.json           # Multi-compiler build presets
├── AGENTS.md                   # Coding conventions and build requirements
├── PRD.md                      # Product requirements document
├── .gitignore                  # Excludes out/ directory
│
├── cmake/                      # CMake module scripts
│   ├── CompilerOptions.cmake   # Compiler flags per platform
│   ├── Vulkan.cmake            # Vulkan SDK detection
│   ├── SDL3.cmake              # SDL3 detection
│   ├── ImGui.cmake             # ImGui detection + custom targets
│   └── NlohmannJson.cmake      # nlohmann/json detection
│
├── src/                        # Application source
│   ├── CMakeLists.txt          # Source file registration
│   ├── main.cpp                # Entry point (RAII Application)
│   │
│   ├── core/                   # Core subsystems
│   │   ├── application.hpp/cpp # Application orchestrator (main loop, tray, resize)
│   │   ├── vulkan.hpp/cpp      # Vulkan lifecycle management
│   │   ├── imgui_wrapper.hpp/cpp # ImGui context and frame management
│   │   ├── input_manager.hpp/cpp  # Raw input, key/gamepad bindings
│   │   ├── task_manager.hpp/cpp   # Background worker thread pool
│   │   ├── audio_manager.hpp/cpp    # SDL3 audio stream, procedural chimes
│   │   └── logger.hpp/cpp        # Thread-safe log console
│   │
│   └── config/                 # Configuration
│       ├── config.hpp          # Config struct with Load/Save
│       └── config.cpp          # JSON serialization via nlohmann/json
│
└── out/                        # Build output (gitignored)
    ├── build/                  # CMake build artifacts
    ├── bin/<CONFIG>/           # Executable + DLLs
    └── lib/<CONFIG>/           # Static libraries
```

## Key File Descriptions

### Entry Point

| File | Lines | Purpose |
|------|-------|---------|
| `src/main.cpp` | 23 | RAII Application creation, try/catch wrapper, returns exit code |

### Core Subsystems

| File | Lines | Purpose |
|------|-------|---------|
| `src/core/application.hpp` | 102 | Application class declaration, owns all subsystems as value members |
| `src/core/application.cpp` | 476 | Application implementation: window, init, main loop, tray, UI rendering |
| `src/core/vulkan.hpp` | 109 | VulkanContext class, VulkanError namespace, all Vulkan handle getters |
| `src/core/vulkan.cpp` | 444 | Vulkan lifecycle: instance, device, swapchain, frame rendering pipeline |
| `src/core/imgui_wrapper.hpp` | 46 | ImGuiContext class, frame management, Vulkan integration |
| `src/core/imgui_wrapper.cpp` | 164 | ImGui init (style, backends, fonts), shutdown, frame lifecycle |
| `src/core/input_manager.hpp` | 38 | InputManager: key/gamepad bindings, raw input handler |
| `src/core/input_manager.cpp` | 128 | Win32 raw input registration, message hook, cross-platform stubs |
| `src/core/task_manager.hpp` | 66 | TaskManager with template Enqueue(), jthread worker |
| `src/core/task_manager.cpp` | 79 | Worker loop with stop_token, task queue, exception handling |
| `src/core/audio_manager.hpp` | 34 | AudioManager: SDL audio stream wrapper |
| `src/core/audio_manager.cpp` | 117 | Dual-tone chime synthesis, ADSR envelope, 44.1kHz float output |
| `src/core/logger.hpp` | 46 | Logger: static methods, thread-safe ring buffer, ImGui console |
| `src/core/logger.cpp` | 133 | Log routing, color-coded console, filtering, auto-scroll |

### Configuration

| File | Lines | Purpose |
|------|-------|---------|
| `src/config/config.hpp` | 26 | Config struct with 5 settings, Load/Save declarations |
| `src/config/config.cpp` | 70 | JSON parsing with type checking, graceful fallback |

### Build System

| File | Lines | Purpose |
|------|-------|---------|
| `CMakeLists.txt` | 66 | Root: C++20, output dirs, dependency includes, executable, DLL copy |
| `src/CMakeLists.txt` | 29 | Source file registration (explicit list, no GLOB) |
| `cmake/CompilerOptions.cmake` | 45 | MSVC/GCC/Clang flags, debug/release config |
| `cmake/Vulkan.cmake` | 42 | find_package > FetchContent fallback for Vulkan headers |
| `cmake/SDL3.cmake` | 37 | find_package > FetchContent fallback for SDL3 |
| `cmake/ImGui.cmake` | 66 | find_package > FetchContent, custom imgui_core/imgui_impl targets |
| `cmake/NlohmannJson.cmake` | 24 | find_package > FetchContent for nlohmann/json |

## Namespace Organization

All application code is in the `app` namespace (`src/core/` and `src/config/`).

- `app::Application` — Main application class
- `app::VulkanContext` — Vulkan resource management
- `app::ImGuiContext` — ImGui lifecycle
- `app::InputManager` — Input handling
- `app::TaskManager` — Background task execution
- `app::AudioManager` — Audio output
- `app::Logger` — Logging utility
- `app::Config` — Configuration storage

## Header/Implementation Pairing

Each class follows the one-header-one-implementation convention:
- `*.hpp` contains class declaration, enum types, struct definitions
- `*.cpp` contains all method implementations
- `#pragma once` used for all headers
- Forward declarations used to minimize include dependencies
