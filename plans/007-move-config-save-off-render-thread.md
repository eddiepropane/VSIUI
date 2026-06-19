# Plan 007: Move config save off the render thread

> **Executor instructions**: Follow this plan step by step. Run every
> verification command and confirm the expected result before moving to the
> next step. If anything in the "STOP conditions" section occurs, stop and
> report — do not improvise. When done, update the status row for this plan
> in `plans/README.md` — unless a reviewer dispatched you and told you they
> maintain the index.
>
> **Drift check (run first)**: `git diff --stat 0ad71fc..HEAD -- src/core/application.cpp src/core/application.hpp src/config/config.hpp src/config/config.cpp`
> If any in-scope file changed since this plan was written, compare the
> "Current state" excerpts against the live code before proceeding; on a
> mismatch, treat it as a STOP condition.

## Status

- **Priority**: P3
- **Effort**: S
- **Risk**: LOW
- **Depends on**: none
- **Category**: perf
- **Planned at**: commit `0ad71fc`, 2026-06-19

## Why this matters

`Application::RenderUI()` calls `m_config.Save("config.json")` synchronously inside the ImGui render loop (line 357). While the JSON file is small, disk I/O on the render thread can cause frame hitches — especially on slow storage or when the OS buffers the write. Moving the save to the background task queue eliminates this hitch with minimal code change.

## Current state

- `src/core/application.cpp:356-358`:
  ```cpp
  if (configChanged) {
    m_config.Save("config.json");
  }
  ```
  This runs inside `RenderUI()`, which is called every frame on the main thread.

- `src/core/application.cpp:297` — `m_taskManager.Enqueue([]() { ... })` demonstrates the existing pattern for background work.

- `src/config/config.cpp:63-87` — `Config::Save()` writes JSON to disk using `std::ofstream`.

## Commands you will need

| Purpose | Command | Expected on success |
|---------|---------|---------------------|
| Build Debug | `cmake --build --preset MSVC-debug` | exit 0, no errors |

## Scope

**In scope**:
- `src/core/application.cpp` — change `m_config.Save()` to use `m_taskManager.Enqueue()`

**Out of scope**:
- Making Config thread-safe (it's already const in Save, and the struct is only modified from the main thread)
- Adding debouncing or batching to saves
- Changing the Config class interface

## Git workflow

- Branch: `advisor/007-async-config-save`
- Commit message style: `perf: move config save to background thread`

## Steps

### Step 1: Move config save to background task

In `src/core/application.cpp`, in `RenderUI()`, replace lines 356-358:

```cpp
// Before:
  if (configChanged) {
    m_config.Save("config.json");
  }

// After:
  if (configChanged) {
    app::Config configCopy = m_config;
    m_taskManager.Enqueue([configCopy]() {
      configCopy.Save("config.json");
    });
  }
```

The lambda captures a copy of the Config struct (which is small — 5 POD fields). The save runs on the background worker thread. Since `Save()` is a `const` method and only reads the struct, no mutex is needed.

**Verify**: `grep -n "m_config.Save" src/core/application.cpp` → no direct calls (only inside the lambda)

### Step 2: Build and verify

```
cmake --build --preset MSVC-debug
```

**Verify**: exit 0, no errors

## Test plan

No new tests — this is a threading change. Manual verification:
1. Build and run the application
2. Change settings in the UI (VSync mode, target FPS, tray options)
3. Verify `config.json` is still written correctly
4. Observe that UI remains responsive during saves

## Done criteria

- [ ] `grep -n "m_config.Save" src/core/application.cpp` → only inside a lambda, not called directly in RenderUI
- [ ] Build succeeds with `cmake --build --preset MSVC-debug`
- [ ] No files outside the in-scope list are modified

## STOP conditions

- The code at the locations in "Current state" doesn't match the excerpts.
- A build step fails twice after a reasonable fix attempt.
- The Config struct gains non-trivial members (std::string, etc.) that make copying expensive — report and suggest a different approach.

## Maintenance notes

- If Config grows to include `std::string` members (e.g., window title, font path), the copy in the lambda will allocate. At that point, consider using `std::shared_ptr<Config>` or a snapshot pattern instead of value copy.
- The background save means there's a brief window where the in-memory config differs from disk. If the app crashes immediately after a config change, the change may be lost. This is acceptable for a GUI settings file.
- The TaskManager runs tasks sequentially, so multiple rapid config changes will queue saves in order — the last one wins, which is correct.
