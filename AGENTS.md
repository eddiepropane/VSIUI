# AGENTS.md - Agentic Coding Guidelines

## Build System
- **MSVC Visual Studio 2026 Build Tools including Clang and multiplatform build tools
- **Ninja build system
- **Vulkan SDK 1.4.341.1
- **ImGui 1.92.7
- **SDL3 3.4.8
- **MCP use context7

## Code Style

## General Principles

- **C++20 standard** is required (see CMakeLists.txt)
- Use modern C++ features: `[[maybe_unused]]`, `std::format`, `concepts`, `ranges`
- Enable warnings as errors on MSVC with `/WX-` (currently warnings not errors)
- Use `/W4` warning level on MSVC, `-Wall -Wextra -Wpedantic` on GCC/Clang
- cmake build system to follow a find_package > FetchContent approach to identify pre-installed/configured libraries prior to fetching, if package is located we still need the fallback FetchContent method within relevant CMakeLists.txt files

## File Organization

- Header files: `.hpp` extension
- Implementation files: `.cpp` extension
- One class per file pair (e.g., `detector.hpp` / `detector.cpp`)
- Use `#pragma once` instead of include guards
- Organize by feature: `src/core/`, `src/ui/`, `src/config/`, `src/platform/`

## Naming Conventions

- **Classes**: `PascalCase` (e.g., `Application`)
- **Functions**: `PascalCase` (e.g., `initialize()`, `run()`)
- **Variables**: `camelCase` (e.g., `deviceId`, `frameCount`)
- **Constants**: `kCamelCase` or `UPPER_SNAKE_CASE` (e.g., `kDefaultPort`, `MAX_BUFFER_SIZE`)
- **Private members**: `m_` prefix (e.g., `m_settings`)

## Imports and Headers

- Use `<prefix>` for system libraries: `<iostream>`, `<vector>`, `<string>`
- Use `"relative/path.hpp"` for project headers
- Order: 1) Standard library, 2) External libraries, 3) Project headers
- Group by category with blank lines between groups

## FetchContent Partial example will need tailoring for this app and other required libraries 

# =============================================================================
# ImGui - FetchContent
# =============================================================================
FetchContent_Declare(
    ImGui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.92.7
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE
)
declare_and_make_available(imgui)

# Create imgui library target with core sources
FetchContent_GetProperties(imgui)
set(IMGUI_CORE_SOURCES
    ${ImGui_SOURCE_DIR}/imgui.cpp
    ${ImGui_SOURCE_DIR}/imgui_demo.cpp
    ${ImGui_SOURCE_DIR}/imgui_draw.cpp
    ${ImGui_SOURCE_DIR}/imgui_tables.cpp
    ${ImGui_SOURCE_DIR}/imgui_widgets.cpp
)

add_library(imgui STATIC ${IMGUI_CORE_SOURCES})

target_include_directories(imgui PUBLIC
    ${ImGui_SOURCE_DIR}
    ${ImGui_SOURCE_DIR}/backends
)

# Create imgui_impl library target with backend sources
set(IMGUI_IMPL_SOURCES
    ${ImGui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${ImGui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)

add_library(imgui_impl STATIC ${IMGUI_IMPL_SOURCES})

target_include_directories(imgui_impl PUBLIC
    ${ImGui_SOURCE_DIR}
    ${ImGui_SOURCE_DIR}/backends
)

target_link_libraries(imgui_impl PUBLIC
    ImGui
    Vulkan::Vulkan
)

### Thread Safety

- Use `std::mutex` for shared mutable state
- Consider `std::atomic` for simple counters
- Document thread ownership in class comments

## Example Project Structure

```
CMakeLists.txt
CMakePresets.json
cmake/                    # CMake files for CompilerOptions, Dependencies, then a .cmake for individual components required Imgui, OpenCV etc.
libs/                     # User provided build libraries (ImGui, SDL3)
src/
├── main.cpp             # Application entry point
├── CMakeLists.txt       # Source build configuration
├── ui/                  # ImGui interface
└── platform/            # Platform-specific code

## Project Context

**Project:** gui-test-app — Start of fresh application building a stable and performant GUI for future use.
**Stack:** SDL3 (windowing/input), Vulkan (rendering), ImGui (UI), CMake + Ninja (build)
**Platform:** Windows first (MSVC), Linux/macOS later

**Key constraints:**
- Real-time rendering at target framerate
- Vulkan swapchain + framebuffers must be recreated on window resize

## GSD Workflow

This project uses the Get Shit Done (GSD) workflow for phased development.

**Current state:** Phase 1 - Build & Validate Foundation
**Mode:** YOLO (auto-approve)
**Granularity:** Standard (5-8 phases, 3-5 plans each)

**Planning artifacts:**
- `.planning/PROJECT.md` — Project context and requirements
- `.planning/REQUIREMENTS.md` — Scoped v1 requirements with REQ-IDs
- `.planning/ROADMAP.md` — Phase structure with success criteria
- `.planning/STATE.md` — Current phase and milestone tracking
- `.planning/config.json` — Workflow preferences

**Workflow commands:**
- `/gsd-discuss-phase 1` — Gather context and clarify approach
- `/gsd-plan-phase 1` — Skip discussion, plan directly
- `/gsd-complete-milestone` — Archive completed milestone

**Execution rules:**
- Read `.planning/STATE.md` and `.planning/ROADMAP.md` before planning
- Follow requirements from `.planning/REQUIREMENTS.md`
- All 30 requirements map to Phase 1 (Build & Validate)
- Verify work against success criteria in ROADMAP.md


