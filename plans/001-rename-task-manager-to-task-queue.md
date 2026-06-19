# Plan 001: Rename TaskManager to TaskQueue to match single-threaded reality

> **Executor instructions**: Follow this plan step by step. Run every
> verification command and confirm the expected result before moving to the
> next step. If anything in the "STOP conditions" section occurs, stop and
> report — do not improvise. When done, update the status row for this plan
> in `plans/README.md` — unless a reviewer dispatched you and told you they
> maintain the index.
>
> **Drift check (run first)**: `git diff --stat 0ad71fc..HEAD -- src/core/task_manager.hpp src/core/task_manager.cpp src/core/application.hpp src/core/application.cpp src/CMakeLists.txt`
> If any in-scope file changed since this plan was written, compare the
> "Current state" excerpts against the live code before proceeding; on a
> mismatch, treat it as a STOP condition.

## Status

- **Priority**: P2
- **Effort**: S
- **Risk**: LOW
- **Depends on**: none
- **Category**: tech-debt
- **Planned at**: commit `0ad71fc`, 2026-06-19

## Why this matters

The class `TaskManager` creates a single `std::jthread` but is named and documented as a "thread pool." This misleads anyone reading the architecture. Renaming to `TaskQueue` (or `BackgroundWorker`) accurately describes what it does: a single-threaded task queue with future-based result retrieval.

## Current state

- `src/core/task_manager.hpp` — header declaring `class TaskManager` with one `std::jthread` member (`m_workerThread`, singular)
- `src/core/task_manager.cpp` — implementation; `Initialize()` creates one thread at line 20
- `src/core/application.hpp:77` — member `app::TaskManager m_taskManager;`
- `src/core/application.cpp:74` — `m_taskManager.Initialize();`
- `src/core/application.cpp:297` — `m_taskManager.Enqueue([]() { ... });`
- `src/core/application.cpp:393` — `m_taskManager.Shutdown();`
- `src/CMakeLists.txt:16` — `core/task_manager.cpp` in source list

The class works correctly. The only change is renaming for accuracy.

## Commands you will need

| Purpose | Command | Expected on success |
|---------|---------|---------------------|
| Build Debug | `cmake --build --preset MSVC-debug` | exit 0, no errors |
| Build Release | `cmake --build --preset MSVC-release` | exit 0, no errors |

## Scope

**In scope**:
- `src/core/task_manager.hpp` — rename class `TaskManager` → `TaskQueue`
- `src/core/task_manager.cpp` — rename class references
- `src/core/application.hpp` — update member type and name
- `src/core/application.cpp` — update all usages
- `src/CMakeLists.txt` — rename source files (task_manager → task_queue)

**Out of scope**:
- Any behavioral changes to the task queue
- Adding additional worker threads (separate plan)
- Other source files not listed above

## Git workflow

- Branch: `advisor/001-rename-task-manager`
- Commit message style: `refactor: rename TaskManager to TaskQueue`

## Steps

### Step 1: Rename source files

Rename the file pair:
- `src/core/task_manager.hpp` → `src/core/task_queue.hpp`
- `src/core/task_manager.cpp` → `src/core/task_queue.cpp`

**Verify**: `ls src/core/task_queue.*` → two files exist, `ls src/core/task_manager.*` → no such file

### Step 2: Update task_queue.hpp

In `src/core/task_queue.hpp`:
1. Replace all occurrences of `TaskManager` with `TaskQueue` (class name, constructor, destructor)
2. Keep all member variables and methods identical

**Verify**: `grep -n "TaskManager" src/core/task_queue.hpp` → no matches

### Step 3: Update task_queue.cpp

In `src/core/task_queue.cpp`:
1. Change `#include "task_manager.hpp"` to `#include "task_queue.hpp"`
2. Replace all `TaskManager::` with `TaskQueue::`

**Verify**: `grep -n "TaskManager\|task_manager" src/core/task_queue.cpp` → no matches

### Step 4: Update application.hpp

In `src/core/application.hpp`:
1. Change `#include "task_manager.hpp"` to `#include "task_queue.hpp"`
2. Change member declaration from `app::TaskManager m_taskManager;` to `app::TaskQueue m_taskQueue;`

**Verify**: `grep -n "TaskManager\|task_manager" src/core/application.hpp` → no matches

### Step 5: Update application.cpp

In `src/core/application.cpp`:
1. Replace all `m_taskManager` with `m_taskQueue` (3 occurrences: Initialize, Enqueue, Shutdown)

**Verify**: `grep -n "m_taskManager" src/core/application.cpp` → no matches

### Step 6: Update src/CMakeLists.txt

In `src/CMakeLists.txt`:
1. Change `core/task_manager.cpp` to `core/task_queue.cpp`

**Verify**: `grep -n "task_manager" src/CMakeLists.txt` → no matches

### Step 7: Build and verify

Run the build to confirm no compilation errors:
```
cmake --build --preset MSVC-debug
```

**Verify**: exit 0, no compilation errors mentioning task_manager or TaskManager

## Test plan

No new tests — this is a pure rename with no behavioral change. The build succeeding is sufficient verification.

## Done criteria

- [ ] `grep -rn "TaskManager\|task_manager" src/` returns no matches
- [ ] Build succeeds with `cmake --build --preset MSVC-debug`
- [ ] No files outside the in-scope list are modified (`git status`)
- [ ] `plans/README.md` status row updated

## STOP conditions

- The code at the locations in "Current state" doesn't match the excerpts (codebase has drifted).
- A build step fails twice after a reasonable fix attempt.
- The fix requires touching an out-of-scope file.

## Maintenance notes

- This is a rename-only change. If the task system is later extended to a real thread pool, the name `TaskQueue` still fits (a queue dispatched to N workers).
- The `Enqueue` method returns `std::future` — callers don't need to change.
