# Plan 003: Remove redundant Shutdown call in Application::Run

> **Executor instructions**: Follow this plan step by step. Run every
> verification command and confirm the expected result before moving to the
> next step. If anything in the "STOP conditions" section occurs, stop and
> report — do not improvise. When done, update the status row for this plan
> in `plans/README.md` — unless a reviewer dispatched you and told you they
> maintain the index.
>
> **Drift check (run first)**: `git diff --stat 0ad71fc..HEAD -- src/core/application.cpp`
> If any in-scope file changed since this plan was written, compare the
> "Current state" excerpts against the live code before proceeding; on a
> mismatch, treat it as a STOP condition.

## Status

- **Priority**: P3
- **Effort**: S
- **Risk**: LOW
- **Depends on**: none
- **Category**: correctness
- **Planned at**: commit `0ad71fc`, 2026-06-19

## Why this matters

`Application::Run()` explicitly calls `Shutdown()` at line 205 before returning. Then `~Application()` calls `Shutdown()` again at line 25. The atomic guards in each subsystem prevent double-destruction, so there's no crash — but the redundant call is confusing and violates the RAII principle this codebase follows elsewhere (VulkanContext, ImGuiContext, AudioManager all rely on destructors for cleanup).

The fix: remove the explicit `Shutdown()` call from `Run()` and let the destructor handle it, consistent with how other subsystems work.

## Current state

- `src/core/application.cpp:205` — `Shutdown();` inside `Run()`, after the main loop
- `src/core/application.cpp:25` — `Application::~Application() { Shutdown(); }`
- The `Shutdown()` method (lines 388-413) destroys all subsystems in reverse order

Both calls are guarded by atomic/exchange patterns in subsystems, so the second call is a no-op. The intent is for the destructor to own cleanup.

## Commands you will need

| Purpose | Command | Expected on success |
|---------|---------|---------------------|
| Build Debug | `cmake --build --preset MSVC-debug` | exit 0, no errors |

## Scope

**In scope**:
- `src/core/application.cpp` — remove line 205 (`Shutdown();`)

**Out of scope**:
- The `Shutdown()` method itself
- The destructor
- Any other files

## Git workflow

- Branch: `advisor/003-remove-double-shutdown`
- Commit message style: `fix: remove redundant Shutdown call in Application::Run`

## Steps

### Step 1: Remove redundant Shutdown call

In `src/core/application.cpp`, in the `Run()` method, remove line 205:

```cpp
  // Before:
  Shutdown();
  return 0;

  // After:
  return 0;
```

**Verify**: `grep -n "Shutdown" src/core/application.cpp` → only matches in the `Shutdown()` method definition (line 388) and the destructor (line 25)

### Step 2: Build and verify

```
cmake --build --preset MSVC-debug
```

**Verify**: exit 0, no errors

## Test plan

No new tests — behavioral change is removing a redundant no-op call. Manual verification: application should still shut down cleanly on window close or tray quit.

## Done criteria

- [ ] `grep -n "Shutdown" src/core/application.cpp` → only in `Shutdown()` definition and destructor
- [ ] Build succeeds with `cmake --build --preset MSVC-debug`
- [ ] No files outside the in-scope list are modified

## STOP conditions

- The code at the locations in "Current state" doesn't match the excerpts.
- A build step fails twice after a reasonable fix attempt.

## Maintenance notes

- The destructor now sole owner of cleanup. If `Run()` ever needs to release resources before the object is destroyed (e.g., for error recovery mid-loop), `Shutdown()` can be called explicitly — but the normal exit path relies on RAII.
- Subsystem destructors (VulkanContext, ImGuiContext, AudioManager, TaskManager) all call their own `Shutdown()` in their destructors, so double-calls are safe.
