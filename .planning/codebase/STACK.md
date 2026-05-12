---
focus: tech
last_mapped: 2026-05-12
---

# Technology Stack

## Languages & Runtime

| Language | Standard | Purpose |
|----------|----------|---------|
| C++ | C++20 | All application source code |

**Compiler support:**
- **MSVC** (cl.exe) — Primary, Windows
- **Clang** (clang-cl.exe) — Windows, with lld-link.exe linker
- **GCC** (gcc/g++) — Linux/macOS, with Unix Makefiles generator

## Dependencies

### External Libraries

| Library | Version | Source | Purpose |
|---------|---------|--------|---------|
| SDL3 | 3.4.8 | find_package / FetchContent | Windowing, input, audio, event loop |
| Vulkan SDK | 1.4.341.1 | find_package / FetchContent (headers) | Graphics rendering, swapchain management |
| ImGui | 1.92.7 | find_package / FetchContent | Immediate mode UI rendering |
| nlohmann/json | v3.11.3 | find_package / FetchContent | Configuration file (JSON) serialization |

### Build System

| Tool | Version/Role |
|------|-------------|
| CMake | 3.20+ minimum |
| Ninja | Build generator |
| MSVC Build Tools 2026 | Compiler (cl.exe) |
| Clang 18+ | Alternative compiler (clang-cl) |
| GCC 11+ | Cross-platform compiler |

### Build Configuration

- **C++ Standard:** C++20 (`CMAKE_CXX_STANDARD 20`)
- **Warning Level:** `/W4` on MSVC, `-Wall -Wextra -Wpedantic` on GCC/Clang
- **Exception Handling:** `/EHsc` (MSVC), standard on GCC/Clang
- **UTF-8 Source:** `/utf-8` on MSVC
- **Debug:** `/Od /Zi`, `_DEBUG` defined
- **Release:** `/O2 /Zi`, `NDEBUG` defined

### CMake Module Files

| File | Purpose |
|------|---------|
| `cmake/CompilerOptions.cmake` | Compiler flags per platform |
| `cmake/Vulkan.cmake` | Vulkan SDK detection (find_package > FetchContent fallback) |
| `cmake/SDL3.cmake` | SDL3 detection (find_package > FetchContent fallback) |
| `cmake/ImGui.cmake` | ImGui detection with custom target setup (find_package > FetchContent fallback) |
| `cmake/NlohmannJson.cmake` | nlohmann/json detection (find_package > FetchContent fallback) |

### Dependency Resolution Strategy

All dependencies follow a **find_package > FetchContent** pattern:
1. Try `find_package` first (for pre-installed SDKs)
2. Fall back to `FetchContent` with `GIT_SHALLOW TRUE` for on-demand fetch
3. Custom target aliases ensure consistent interface across both paths

## Configuration

| File | Purpose |
|------|---------|
| `CMakeLists.txt` | Root CMake configuration, target setup, post-build DLL copy |
| `CMakePresets.json` | Multi-compiler presets (MSVC, Clang, GCC) for Debug/Release |
| `cmake/` | Modular CMake dependency resolution scripts |
| `AGENTS.md` | Project coding conventions and build requirements |

## Runtime Dependencies (Windows)

- `SDL3.dll` — Copied to output directory via CMake `TARGET_RUNTIME_DLLS` generator expression
- `vulkan-1.dll` — Provided by graphics driver (system-level)

## Output Layout

```
out/
  build/           # CMake build artifacts
  bin/<CONFIG>/    # Executable + DLLs (gui-test-app.exe, SDL3.dll)
  lib/<CONFIG>/    # Static libraries
```
