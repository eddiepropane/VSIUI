# VSIUI

**Vulkan-SDL3-ImGui UI** — A stable, cross-platform GUI foundation built with modern C++.

## Overview

VSIUI is a base GUI application providing a performant, multi-threaded foundation for future applications. It combines:

- **SDL3** — Windowing, input capture, gamepad, and audio
- **Vulkan** — High-performance graphics rendering
- **ImGui** — Immediate mode UI for in-app tools and debugging

## Architecture

```
┌─────────────────────────────────────────┐
│           Application (Orchestrator)     │
├──────────┬──────────┬──────────┬────────┤
│  Vulkan  │  ImGui   │  Input   │ System │
│ Context  │  Wrapper │ Manager  │ Tray   │
├──────────┴──────────┴──────────┴────────┤
│       Audio Manager │ Logger │ TaskMgr  │
└─────────────────────────────────────────┘
```

- **Dedicated subsystems**: UI, render, and background task threads
- **Strict lifecycle**: Ordered initialization and RAII shutdown
- **Thread-safe logger**: Console output + ImGui in-app console

## Quick Start

### Prerequisites

- **Windows**: MSVC + Visual Studio 2022 Build Tools
- **Linux**: GCC 12+ or Clang 15+
- **macOS**: Clang (Xcode command line tools)
- **Vulkan SDK** 1.4.341.1 or later
- **CMake** 3.20+

### Build

```bash
# Configure and build (Debug)
cmake --preset MSVC-debug
cmake --build --preset MSVC-debug

# Or Release
cmake --preset MSVC-release
cmake --build --preset MSVC-release
```

Output is placed in `build/{Debug,Release}/bin/`.

### Run

```bash
# Debug
.\build\Debug\bin\VSIUI.exe

# Release
.\build\Release\bin\VSIUI.exe
```

## Features

- [x] Vulkan rendering pipeline with swapchain management
- [x] ImGui integration with Vulkan backend
- [x] VRR-optimized frame pacing (mailbox presentation)
- [x] Window resize handling with automatic swapchain rebuild
- [x] Exclusive/non-exclusive input capture
- [x] Gamepad input support
- [x] System tray with minimize-to-tray
- [x] Procedural audio (SDL audio + dual-tone chimes)
- [x] JSON configuration persistence
- [x] Thread-safe logger (console + ImGui console)
- [x] Background task queue with std::future results

## Tech Stack

| Component | Version | Purpose |
|-----------|---------|---------|
| C++ | 20 | Language standard |
| CMake | 3.20+ | Build system |
| SDL3 | 3.4.8 | Windowing, input, audio |
| Vulkan | 1.4.341.1 | Graphics rendering |
| ImGui | 1.92.7 | Immediate mode UI |
| nlohmann/json | latest | Configuration serialization |

## Project Structure

```
CMakeLists.txt
CMakePresets.json
cmake/                    # Compiler options, dependency setup
src/
├── main.cpp              # Entry point
├── CMakeLists.txt        # Source build config
├── core/                 # Core subsystems
│   ├── application.cpp/hpp    # Application orchestrator
│   ├── vulkan.cpp/hpp         # Vulkan context
│   ├── imgui_wrapper.cpp/hpp  # ImGui integration
│   ├── input_manager.cpp/hpp  # Input capture
│   ├── audio_manager.cpp/hpp  # Audio subsystem
│   ├── logger.cpp/hpp         # Thread-safe logger
│   └── task_manager.cpp/hpp   # Background tasks
└── config/
    └── config.cpp/hpp         # JSON config loader/saver
```

## License

MIT
