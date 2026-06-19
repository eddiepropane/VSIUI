# Plan 002: Extract present mode selection into a shared helper

> **Executor instructions**: Follow this plan step by step. Run every
> verification command and confirm the expected result before moving to the
> next step. If anything in the "STOP conditions" section occurs, stop and
> report — do not improvise. When done, update the status row for this plan
> in `plans/README.md` — unless a reviewer dispatched you and told you they
> maintain the index.
>
> **Drift check (run first)**: `git diff --stat 0ad71fc..HEAD -- src/core/vulkan.hpp src/core/vulkan.cpp`
> If any in-scope file changed since this plan was written, compare the
> "Current state" excerpts against the live code before proceeding; on a
> mismatch, treat it as a STOP condition.

## Status

- **Priority**: P3
- **Effort**: S
- **Risk**: LOW
- **Depends on**: none
- **Category**: tech-debt
- **Planned at**: commit `0ad71fc`, 2026-06-19

## Why this matters

`VulkanContext::SetVSyncMode()` and `VulkanContext::SetupSwapchain()` both contain identical 4-line if/else chains that map `m_vsyncMode` (0/1/2) to `VkPresentModeKHR`. If one is updated and the other isn't, the behavior silently diverges. Extracting a helper eliminates this drift risk.

## Current state

- `src/core/vulkan.cpp:194-197` — in `SetupSwapchain`:
  ```cpp
  VkPresentModeKHR requestedMode = VK_PRESENT_MODE_MAILBOX_KHR;
  if (m_vsyncMode == 0) requestedMode = VK_PRESENT_MODE_FIFO_KHR;
  else if (m_vsyncMode == 1) requestedMode = VK_PRESENT_MODE_MAILBOX_KHR;
  else if (m_vsyncMode == 2) requestedMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
  ```
- `src/core/vulkan.cpp:271-274` — in `SetVSyncMode`:
  ```cpp
  VkPresentModeKHR requestedMode = VK_PRESENT_MODE_MAILBOX_KHR;
  if (mode == 0) requestedMode = VK_PRESENT_MODE_FIFO_KHR;
  else if (mode == 1) requestedMode = VK_PRESENT_MODE_MAILBOX_KHR;
  else if (mode == 2) requestedMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
  ```
- `src/core/vulkan.hpp` — no existing helper for this

## Commands you will need

| Purpose | Command | Expected on success |
|---------|---------|---------------------|
| Build Debug | `cmake --build --preset MSVC-debug` | exit 0, no errors |

## Scope

**In scope**:
- `src/core/vulkan.hpp` — add private static helper declaration
- `src/core/vulkan.cpp` — add helper implementation, update both call sites

**Out of scope**:
- Changing the VSync mode mapping logic
- Any other VulkanContext methods
- ImGui or SDL changes

## Git workflow

- Branch: `advisor/002-extract-present-mode`
- Commit message style: `refactor(vulkan): extract present mode selection helper`

## Steps

### Step 1: Add helper declaration to vulkan.hpp

In `src/core/vulkan.hpp`, inside the `private:` section of `VulkanContext` (after line 110), add:

```cpp
static VkPresentModeKHR VSyncModeToPresentMode(int mode);
```

**Verify**: `grep -n "VSyncModeToPresentMode" src/core/vulkan.hpp` → one match

### Step 2: Add helper implementation to vulkan.cpp

In `src/core/vulkan.cpp`, add before `SetupSwapchain` (around line 175):

```cpp
VkPresentModeKHR VulkanContext::VSyncModeToPresentMode(int mode)
{
    switch (mode)
    {
        case 0: return VK_PRESENT_MODE_FIFO_KHR;
        case 2: return VK_PRESENT_MODE_IMMEDIATE_KHR;
        default: return VK_PRESENT_MODE_MAILBOX_KHR;
    }
}
```

**Verify**: `grep -n "VSyncModeToPresentMode" src/core/vulkan.cpp` → two matches (definition + usage)

### Step 3: Update SetupSwapchain

In `src/core/vulkan.cpp`, in `SetupSwapchain` (lines 194-197), replace the 4-line if/else block with:

```cpp
VkPresentModeKHR requestedMode = VSyncModeToPresentMode(m_vsyncMode);
```

Keep the existing fallback array and `ImGui_ImplVulkanH_SelectPresentMode` call unchanged.

**Verify**: Build compiles — the function signature matches.

### Step 4: Update SetVSyncMode

In `src/core/vulkan.cpp`, in `SetVSyncMode` (lines 271-274), replace the 4-line if/else block with:

```cpp
VkPresentModeKHR requestedMode = VSyncModeToPresentMode(mode);
```

Keep the existing `SelectPresentMode`, comparison, and rebuild logic unchanged.

**Verify**: `grep -c "VK_PRESENT_MODE_FIFO_KHR" src/core/vulkan.cpp` → returns 2 (one in the helper, one in the fallback array in SetupSwapchain)

### Step 5: Build and verify

```
cmake --build --preset MSVC-debug
```

**Verify**: exit 0, no errors

## Test plan

No new tests — this is a refactor with identical behavior. Build success is sufficient.

## Done criteria

- [ ] `grep -c "if (m_vsyncMode == 0)" src/core/vulkan.cpp` → 0 (old pattern removed)
- [ ] `grep -c "VSyncModeToPresentMode" src/core/vulkan.cpp` → 3 (definition + 2 call sites)
- [ ] Build succeeds with `cmake --build --preset MSVC-debug`
- [ ] No files outside the in-scope list are modified

## STOP conditions

- The code at the locations in "Current state" doesn't match the excerpts.
- A build step fails twice after a reasonable fix attempt.
- The fix requires touching an out-of-scope file.

## Maintenance notes

- If new present modes are added in the future, only the `switch` in `VSyncModeToPresentMode` needs updating — both call sites automatically pick it up.
- The fallback to `VK_PRESENT_MODE_MAILBOX_KHR` (the `default` case) preserves existing behavior for out-of-range values.
