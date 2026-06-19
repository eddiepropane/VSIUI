# Plan 005: Add GitHub Actions CI/CD pipeline

> **Executor instructions**: Follow this plan step by step. Run every
> verification command and confirm the expected result before moving to the
> next step. If anything in the "STOP conditions" section occurs, stop and
> report — do not improvise. When done, update the status row for this plan
> in `plans/README.md` — unless a reviewer dispatched you and told you they
> maintain the index.
>
> **Drift check (run first)**: `git diff --stat 0ad71fc..HEAD -- .github/ CMakeLists.txt CMakePresets.json cmake/`
> If any in-scope file changed since this plan was written, compare the
> "Current state" excerpts against the live code before proceeding; on a
> mismatch, treat it as a STOP condition.

## Status

- **Priority**: P2
- **Effort**: M
- **Risk**: LOW
- **Depends on**: none
- **Category**: dx
- **Planned at**: commit `0ad71fc`, 2026-06-19

## Why this matters

The project has no automated build verification. Every commit is validated only by manual builds. A CI pipeline catches compilation errors, regressions, and platform-specific issues before they reach the main branch. For a C++ project targeting multiple compilers (MSVC, Clang, GCC), CI is especially valuable.

## Current state

- No `.github/` directory exists
- Build system: CMake + Ninja with presets for MSVC, Clang, GCC (Debug/Release)
- `CMakePresets.json` defines 6 configure presets and 6 build presets
- Target platforms: Windows (MSVC, Clang), Linux (GCC) — Linux deferred to v2 but CI can prepare for it
- No test targets exist yet (Plan 006 adds tests)

## Commands you will need

| Purpose | Command | Expected on success |
|---------|---------|---------------------|
| Verify workflow syntax | `gh workflow list` (if gh CLI available) | shows no workflows or the new one |

## Scope

**In scope**:
- `.github/workflows/build.yml` — new CI workflow file

**Out of scope**:
- Adding test execution (Plan 006 adds tests; this pipeline will be extended then)
- Deployment/release automation
- Code signing or artifact publishing

## Git workflow

- Branch: `advisor/005-add-cicd`
- Commit message style: `ci: add GitHub Actions build pipeline for MSVC and Clang`

## Steps

### Step 1: Create workflow directory

```bash
mkdir -p .github/workflows
```

**Verify**: `ls .github/workflows/` → directory exists

### Step 2: Create build.yml

Create `.github/workflows/build.yml` with the following content:

```yaml
name: Build

on:
  push:
    branches: [main]
  pull_request:
    branches: [main]

jobs:
  build-windows:
    runs-on: windows-latest
    strategy:
      matrix:
        preset: [MSVC-debug, MSVC-release, Clang-debug, Clang-release]
    steps:
      - uses: actions/checkout@v4

      - name: Configure
        run: cmake --preset ${{ matrix.preset }}

      - name: Build
        run: cmake --build --preset ${{ matrix.preset }}

  build-linux:
    runs-on: ubuntu-latest
    strategy:
      matrix:
        preset: [GCC-debug, GCC-release]
    steps:
      - uses: actions/checkout@v4

      - name: Install dependencies
        run: |
          sudo apt-get update
          sudo apt-get install -y cmake ninja-build libvulkan-dev libsdl2-dev

      - name: Configure
        run: cmake --preset ${{ matrix.preset }}

      - name: Build
        run: cmake --build --preset ${{ matrix.preset }}
```

**Verify**: `cat .github/workflows/build.yml` → valid YAML content

### Step 3: Validate YAML syntax

```bash
python3 -c "import yaml; yaml.safe_load(open('.github/workflows/build.yml'))"
```

**Verify**: exit 0, no output (valid YAML)

### Step 4: Verify the workflow is recognized

```bash
gh workflow list 2>/dev/null || echo "gh CLI not available — validate on push"
```

If gh CLI is not available, skip this step — the workflow will be validated on the first push.

## Test plan

No automated tests in this plan. The CI pipeline itself is validated by:
1. YAML syntax check (step 3)
2. First push to GitHub will trigger the workflow

## Done criteria

- [ ] `.github/workflows/build.yml` exists and contains valid YAML
- [ ] Workflow defines build jobs for Windows (MSVC + Clang) and Linux (GCC)
- [ ] No files outside the in-scope list are modified
- [ ] `plans/README.md` status row updated

## STOP conditions

- The `CMakePresets.json` has changed and the preset names no longer match the workflow matrix.
- YAML validation fails.
- The workflow references files or paths that don't exist in the repo.

## Maintenance notes

- When Plan 006 (tests) lands, add a `test` step to each build job: `ctest --test-dir build --preset <preset>` or similar.
- Linux builds use `apt-get` for system Vulkan/SDL packages. If the project moves to FetchContent-only for these, the install step can be removed.
- Consider adding `cmake --build --preset <preset> --target VSIUI` for explicit target specification if the default builds too much.
- The workflow triggers on push to `main` and PRs to `main`. Adjust branch names if the default branch differs.
