# Plan 006: Add unit tests for Config, TaskManager, and Logger

> **Executor instructions**: Follow this plan step by step. Run every
> verification command and confirm the expected result before moving to the
> next step. If anything in the "STOP conditions" section occurs, stop and
> report — do not improvise. When done, update the status row for this plan
> in `plans/README.md` — unless a reviewer dispatched you and told you they
> maintain the index.
>
> **Drift check (run first)**: `git diff --stat 0ad71fc..HEAD -- src/config/ src/core/task_manager.cpp src/core/task_manager.hpp src/core/logger.cpp src/core/logger.hpp CMakeLists.txt cmake/`
> If any in-scope file changed since this plan was written, compare the
> "Current state" excerpts against the live code before proceeding; on a
> mismatch, treat it as a STOP condition.

## Status

- **Priority**: P2
- **Effort**: L
- **Risk**: LOW
- **Depends on**: none (but ideally after Plan 001 renames TaskManager)
- **Category**: tests
- **Planned at**: commit `0ad71fc`, 2026-06-19

## Why this matters

The project has zero test coverage. Config, TaskManager, and Logger are the three subsystems that can be unit-tested without Vulkan or SDL window dependencies. Adding tests for these provides regression safety and establishes the testing pattern for future subsystems.

## Current state

- `src/config/config.hpp` — `Config` struct with `Load()` and `Save()` methods
- `src/config/config.cpp` — uses `nlohmann/json` for serialization, `SDL_GetBasePath()` for path resolution
- `src/core/task_manager.hpp` — `TaskManager` class with `Initialize()`, `Shutdown()`, `Enqueue()`
- `src/core/task_manager.cpp` — single jthread worker, condition variable, packaged_task
- `src/core/logger.hpp` — `Logger` class with static `Log()`, `GetMessages()`, `Clear()`, `DrawConsole()`
- `src/core/logger.cpp` — deque-based ring buffer with mutex protection
- No test framework is currently configured
- No `tests/` directory exists

## Commands you will need

| Purpose | Command | Expected on success |
|---------|---------|---------------------|
| Build tests | `cmake --build --preset MSVC-debug --target VSIUI_tests` | exit 0 |
| Run tests | `ctest --test-dir build --output-on-failure` | all pass |

## Scope

**In scope**:
- `CMakeLists.txt` — add test target and Catch2 dependency
- `tests/CMakeLists.txt` — new test build configuration
- `tests/test_config.cpp` — Config load/save tests
- `tests/test_task_manager.cpp` — TaskManager lifecycle and enqueue tests
- `tests/test_logger.cpp` — Logger thread safety and filtering tests

**Out of scope**:
- Testing VulkanContext, ImGuiContext, AudioManager (require SDL/Vulkan runtime)
- Integration tests
- InputManager tests (Win32-specific)

## Git workflow

- Branch: `advisor/006-add-unit-tests`
- Commit message style: `test: add unit tests for Config, TaskManager, and Logger`

## Steps

### Step 1: Add Catch2 via FetchContent

In the root `CMakeLists.txt`, add after the existing dependency includes (after line 31):

```cmake
# =============================================================================
# Test Framework (Catch2)
# =============================================================================
include(cmake/Catch2.cmake)
```

Create `cmake/Catch2.cmake`:

```cmake
# =============================================================================
# Catch2 - Test Framework
# =============================================================================
include(FetchContent)

find_package(Catch2 3 QUIET)

if(Catch2_FOUND)
    message(STATUS "Found Catch2 via find_package")
else()
    message(STATUS "Catch2 not found via find_package. Using FetchContent fallback.")

    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.5.4
        GIT_SHALLOW    TRUE
        GIT_PROGRESS   TRUE
    )

    FetchContent_MakeAvailable(Catch2)
endif()
```

**Verify**: `cat cmake/Catch2.cmake` → valid CMake content

### Step 2: Add test subdirectory to root CMakeLists.txt

In root `CMakeLists.txt`, add after `add_subdirectory(src)` (after line 38):

```cmake
# =============================================================================
# Tests
# =============================================================================
enable_testing()
add_subdirectory(tests)
```

**Verify**: `grep -n "enable_testing\|add_subdirectory(tests)" CMakeLists.txt` → two matches

### Step 3: Create tests/CMakeLists.txt

Create `tests/CMakeLists.txt`:

```cmake
# =============================================================================
# Test sources
# =============================================================================

# Find all test files explicitly (no GLOB)
set(TEST_SOURCES
    test_config.cpp
    test_task_manager.cpp
    test_logger.cpp
)

add_executable(VSIUI_tests ${TEST_SOURCES})

target_link_libraries(VSIUI_tests PRIVATE
    Catch2::Catch2WithMain
    VSIUI_lib
    nlohmann_json::nlohmann_json
)

# Register tests with CTest
include(Catch)
catch_discover_tests(VSIUI_tests)
```

Note: `VSIUI_lib` is not yet a target. We need to refactor the source library. See Step 4.

### Step 4: Create a library target for test linking

The tests need to link against the application source code. Currently `VSIUI` is an executable. We need to extract a library target.

In root `CMakeLists.txt`, modify the executable section (lines 36-46) to:

```cmake
# =============================================================================
# Library (for test linking)
# =============================================================================
add_library(VSIUI_lib STATIC)
add_subdirectory(src)
target_link_libraries(VSIUI_lib PUBLIC
    imgui_core
    imgui_impl
    SDL3::SDL3
    Vulkan::Vulkan
    nlohmann_json::nlohmann_json
)

# =============================================================================
# Executable
# =============================================================================
add_executable(VSIUI)
target_link_libraries(VSIUI PRIVATE VSIUI_lib)
```

**Verify**: `grep -n "VSIUI_lib" CMakeLists.txt` → matches exist

### Step 5: Write test_config.cpp

Create `tests/test_config.cpp`:

```cpp
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_session.hpp>
#include "config/config.hpp"
#include <fstream>
#include <cstdio>

// Helper: write a temp JSON config file
static void WriteTestConfig(const std::string& path, const std::string& json) {
    std::ofstream f(path);
    f << json;
}

TEST_CASE("Config loads valid JSON", "[config]") {
    const std::string testPath = "test_config_load.json";
    WriteTestConfig(testPath, R"({
        "minimizeToTray": true,
        "closeToTray": false,
        "vsyncMode": 2,
        "targetFPS": 144
    })");

    app::Config config;
    bool result = config.Load(testPath);

    REQUIRE(result == true);
    REQUIRE(config.minimizeToTray == true);
    REQUIRE(config.closeToTray == false);
    REQUIRE(config.vsyncMode == 2);
    REQUIRE(config.targetFPS == 144);

    std::remove(testPath.c_str());
}

TEST_CASE("Config returns false for missing file", "[config]") {
    app::Config config;
    bool result = config.Load("nonexistent_config.json");
    REQUIRE(result == false);
}

TEST_CASE("Config handles malformed JSON", "[config]") {
    const std::string testPath = "test_config_bad.json";
    WriteTestConfig(testPath, "{ invalid json }}}");

    app::Config config;
    bool result = config.Load(testPath);

    REQUIRE(result == false);

    std::remove(testPath.c_str());
}

TEST_CASE("Config saves and reloads", "[config]") {
    const std::string testPath = "test_config_save.json";

    app::Config config;
    config.minimizeToTray = true;
    config.closeToTray = true;
    config.vsyncMode = 0;
    config.targetFPS = 60;

    bool saved = config.Save(testPath);
    REQUIRE(saved == true);

    app::Config loaded;
    bool loaded_ok = loaded.Load(testPath);
    REQUIRE(loaded_ok == true);
    REQUIRE(loaded.minimizeToTray == true);
    REQUIRE(loaded.closeToTray == true);
    REQUIRE(loaded.vsyncMode == 0);
    REQUIRE(loaded.targetFPS == 60);

    std::remove(testPath.c_str());
}
```

**Verify**: file exists and compiles

### Step 6: Write test_task_manager.cpp

Create `tests/test_task_manager.cpp`:

```cpp
#include <catch2/catch_test_macros.hpp>
#include "core/task_manager.hpp"
#include <atomic>
#include <chrono>
#include <thread>

TEST_CASE("TaskManager initializes and shuts down", "[task_manager]") {
    app::TaskManager tm;
    tm.Initialize();
    // Double init should be safe
    tm.Initialize();
    tm.Shutdown();
    // Double shutdown should be safe
    tm.Shutdown();
}

TEST_CASE("TaskManager executes enqueued task", "[task_manager]") {
    app::TaskManager tm;
    tm.Initialize();

    std::atomic<bool> executed{false};
    auto future = tm.Enqueue([&executed]() {
        executed = true;
        return 42;
    });

    auto status = future.wait_for(std::chrono::seconds(2));
    REQUIRE(status == std::future_status::ready);
    REQUIRE(future.get() == 42);
    REQUIRE(executed == true);

    tm.Shutdown();
}

TEST_CASE("TaskManager handles multiple tasks", "[task_manager]") {
    app::TaskManager tm;
    tm.Initialize();

    std::atomic<int> counter{0};
    for (int i = 0; i < 5; ++i) {
        tm.Enqueue([&counter]() {
            counter.fetch_add(1);
        });
    }

    // Give worker time to process
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    REQUIRE(counter.load() == 5);

    tm.Shutdown();
}
```

**Verify**: file exists and compiles

### Step 7: Write test_logger.cpp

Create `tests/test_logger.cpp`:

```cpp
#include <catch2/catch_test_macros.hpp>
#include "core/logger.hpp"
#include <thread>
#include <vector>

TEST_CASE("Logger stores messages", "[logger]") {
    app::Logger::Clear();
    app::Logger::Info("test info");
    app::Logger::Warning("test warning");
    app::Logger::Error("test error");
    app::Logger::Debug("test debug");

    auto messages = app::Logger::GetMessages();
    REQUIRE(messages.size() >= 4);

    // Check last 4 messages contain our test messages
    bool foundInfo = false, foundWarn = false, foundErr = false, foundDbg = false;
    for (const auto& msg : messages) {
        if (msg.text == "test info") foundInfo = true;
        if (msg.text == "test warning") foundWarn = true;
        if (msg.text == "test error") foundErr = true;
        if (msg.text == "test debug") foundDbg = true;
    }
    REQUIRE(foundInfo);
    REQUIRE(foundWarn);
    REQUIRE(foundErr);
    REQUIRE(foundDbg);
}

TEST_CASE("Logger thread safety", "[logger]") {
    app::Logger::Clear();

    auto writer = [](int id) {
        for (int i = 0; i < 100; ++i) {
            app::Logger::Info("thread " + std::to_string(id) + " msg " + std::to_string(i));
        }
    };

    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back(writer, i);
    }
    for (auto& t : threads) {
        t.join();
    }

    auto messages = app::Logger::GetMessages();
    REQUIRE(messages.size() >= 400);
}

TEST_CASE("Logger clear works", "[logger]") {
    app::Logger::Info("before clear");
    app::Logger::Clear();
    auto messages = app::Logger::GetMessages();
    REQUIRE(messages.empty());
}
```

**Verify**: file exists and compiles

### Step 8: Build and run tests

```bash
cmake --preset MSVC-debug
cmake --build --preset MSVC-debug --target VSIUI_tests
ctest --test-dir build --output-on-failure
```

**Verify**: exit 0, all tests pass

## Test plan

Tests are the deliverable. 10 tests across 3 files:
- Config: 4 tests (load, missing file, malformed, save-reload)
- TaskManager: 3 tests (lifecycle, single task, multiple tasks)
- Logger: 3 tests (store messages, thread safety, clear)

## Done criteria

- [ ] `tests/` directory exists with 3 test files
- [ ] `cmake/Catch2.cmake` exists
- [ ] `cmake --build --preset MSVC-debug --target VSIUI_tests` exits 0
- [ ] `ctest --test-dir build --output-on-failure` shows all tests passing
- [ ] No files outside the in-scope list are modified
- [ ] `plans/README.md` status row updated

## STOP conditions

- Catch2 FetchContent fails to download (network issue) — report and suggest manual install.
- The VSIUI_lib target creation breaks the existing VSIUI executable build.
- Tests fail due to platform-specific behavior (e.g., file paths on Windows vs Linux).

## Maintenance notes

- New subsystems should add corresponding test files in `tests/`.
- If Plan 001 (rename TaskManager) is done first, update the test to use `TaskQueue`.
- The `test_config.cpp` tests create/delete temp files — ensure test cleanup runs even on failure (Catch2 SECTIONs handle this).
- Logger tests use `Clear()` to reset state — tests must not run in parallel (they share the static logger state).
- The CI pipeline (Plan 005) should be extended to run `ctest` after building.
