# Plan 004: Add exception safety to Vulkan frame rendering path

> **Executor instructions**: Follow this plan step by step. Run every
> verification command and confirm the expected result before moving to the
> next step. If anything in the "STOP conditions" section occurs, stop and
> report — do not improvise. When done, update the status row for this plan
> in `plans/README.md` — unless a reviewer dispatched you and told you they
> maintain the index.
>
> **Drift check (run first)**: `git diff --stat 0ad71fc..HEAD -- src/core/application.cpp src/core/vulkan.cpp src/core/vulkan.hpp`
> If any in-scope file changed since this plan was written, compare the
> "Current state" excerpts against the live code before proceeding; on a
> mismatch, treat it as a STOP condition.

## Status

- **Priority**: P1
- **Effort**: M
- **Risk**: MED
- **Depends on**: none
- **Category**: bug
- **Planned at**: commit `0ad71fc`, 2026-06-19

## Why this matters

`Application::ProcessFrame()` calls `m_vulkan.BeginFrame()`, `m_vulkan.RenderDrawData()`, and `m_vulkan.EndFrameAndPresent()` without any exception handling. If `vkQueueSubmit`, `vkEndCommandBuffer`, or `vkCmdBeginRenderPass` throws (via `VulkanError::ThrowIfFailed`), the application crashes with an unhandled exception — losing the render pass, command buffer state, and potentially corrupting the Vulkan device state.

The fix: wrap the frame rendering call in `ProcessFrame()` with a try/catch that sets `m_swapChainRebuild = true` so the next frame retries with a fresh swapchain, rather than crashing.

## Current state

- `src/core/application.cpp:243-268` — `ProcessFrame()`:
  ```cpp
  void Application::ProcessFrame() {
    m_imgui.NewFrame();
    RenderUI();
    m_imgui.Render();
    ImDrawData *draw_data = ImGui::GetDrawData();
    const bool is_minimized = ...;
    if (is_minimized) return;
    if (m_vulkan.BeginFrame()) {
      m_vulkan.RenderDrawData(draw_data);
      m_vulkan.EndFrameAndPresent();
    }
  }
  ```
  No try/catch around the Vulkan calls.

- `src/core/vulkan.cpp:348-444` — `BeginFrame()` and `EndFrameAndPresent()` both call `VulkanError::ThrowIfFailed` which throws `std::runtime_error`.

- `src/core/application.cpp:184` — `ProcessFrame()` is called from the main loop without protection.

## Commands you will need

| Purpose | Command | Expected on success |
|---------|---------|---------------------|
| Build Debug | `cmake --build --preset MSVC-debug` | exit 0, no errors |

## Scope

**In scope**:
- `src/core/application.cpp` — wrap Vulkan frame calls in try/catch

**Out of scope**:
- Changing VulkanError::ThrowIfFailed behavior
- Modifying VulkanContext methods
- Adding retry logic beyond the single-frame rebuild flag

## Git workflow

- Branch: `advisor/004-exception-safe-frame`
- Commit message style: `fix: catch Vulkan exceptions in frame rendering to prevent crash`

## Steps

### Step 1: Add try/catch around Vulkan frame calls

In `src/core/application.cpp`, in `ProcessFrame()` (lines 260-267), wrap the Vulkan calls:

```cpp
    // Begin Vulkan frame (acquires swapchain image)
    try {
      if (m_vulkan.BeginFrame()) {
        // Record ImGui primitives into Vulkan command buffer
        m_vulkan.RenderDrawData(draw_data);

        // End Vulkan frame and present to swapchain
        m_vulkan.EndFrameAndPresent();
      }
    } catch (const std::exception& e) {
      fprintf(stderr, "Vulkan frame error: %s — will rebuild swapchain\n", e.what());
      fflush(stderr);
      m_vulkan.SetSwapChainRebuild(true);
    }
```

The key behavior: on any Vulkan exception, set the swapchain rebuild flag so the next frame triggers `RebuildSwapchain` via `HandleResize()`.

**Verify**: `grep -n "catch" src/core/application.cpp` → two matches (one in Run's top-level catch, one new in ProcessFrame)

### Step 2: Build and verify

```
cmake --build --preset MSVC-debug
```

**Verify**: exit 0, no errors

## Test plan

No automated tests (no test framework in place). Manual verification:
1. Build and run the application
2. Resize the window rapidly during rendering — should not crash
3. If a Vulkan device loss occurs, the app should log the error and attempt swapchain rebuild instead of crashing

## Done criteria

- [ ] `grep -n "catch.*exception" src/core/application.cpp` → at least 2 matches (top-level + ProcessFrame)
- [ ] Build succeeds with `cmake --build --preset MSVC-debug`
- [ ] No files outside the in-scope list are modified

## STOP conditions

- The code at the locations in "Current state" doesn't match the excerpts.
- A build step fails twice after a reasonable fix attempt.
- The catch block introduces a compilation error.

## Maintenance notes

- This is a defensive fix. In practice, Vulkan errors during frame rendering are rare on healthy drivers. The main scenario is device loss (e.g., GPU reset) or swapchain out-of-date race conditions.
- The `SetSwapChainRebuild(true)` call is the same mechanism already used by `BeginFrame()` and `EndFrameAndPresent()` for `VK_ERROR_OUT_OF_DATE_KHR` — this extends it to unexpected exceptions.
- If the app enters a rapid exception loop (e.g., persistent device loss), the error will be logged each frame. A future improvement could add a cooldown or max-retry counter.
