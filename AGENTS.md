# AGENTS.md

This file provides project-scoped guidance to AI agents and contributors working in this repository.

## Project Overview

`ewcalc` is a cross-platform Electronic Warfare engineering calculator. Three strict layers, each depending only on the layer below: a pure C++20 calculation core (`libew`), a platform-agnostic presenter/viewmodel layer (`ewpresenter`), and native-UI frontends per platform (SwiftUI / Qt6 / WinUI 3). See Architecture below for details.

## Session Start

Fleet-wide session-start steps (architecture check, build-path selection):
[Session Start](https://github.com/OldCrow/standards/blob/main/SESSION-START.md).
The steps below are ewcalc's own additions, not a replacement for it.

**Requires CMake ≥ 3.25.** Before building, confirm the toolchain for this platform (see Platform-Specific Notes) is installed. On macOS, always unset Homebrew LLVM environment overrides first — Homebrew sets `CC`/`CXX`/`LDFLAGS` to Homebrew LLVM's libc++, which is ABI-incompatible with the macOS 13.0 deployment target used by the macOS frontend:

```bash
unset LDFLAGS CPPFLAGS CC CXX
```

`scripts/build-macos.sh` does this automatically; run it yourself only when invoking CMake directly.

## Build Commands

Build and test with the presets in `CMakePresets.json` (`cmake --preset release`, then `cmake --build build`; on Windows add `--config Release`) and `ctest`. Platform frontends build through `scripts/build-{macos,linux,windows}`; options are in each script's header. Commands per platform: README.md "Building" and CONTRIBUTING.md "Running tests".

**After a frontend build script, turn the tests back on before `ctest`.** All three scripts configure `build/` with `-DEWCALC_BUILD_TESTS=OFF`, the `release` preset uses the same directory and does not set the option, and the cached `OFF` survives a re-run of the preset: `ctest` then finds no tests and still exits 0. Reconfigure with `cmake --preset release -DEWCALC_BUILD_TESTS=ON` first.

### CMake standard

Full rules: [CMake House Style](https://github.com/OldCrow/standards/blob/main/CMAKE-HOUSE-STYLE.md)
in the fleet standards repo. ewcalc deviations (app, not a library —
subprojects are never embedded elsewhere):
- Unconditional `-Werror` on ewcalc's own targets (no `PROJECT_IS_TOP_LEVEL`
  gate needed — there is no embedding consumer).
- Directory-scope coverage flags before `add_subdirectory` for
  `EWCALC_BUILD_COVERAGE`, deliberately — cross-cutting instrumentation, not
  per-target build config.
- No `install()` — platform scripts (`scripts/build-*.sh`/`.ps1`) own
  packaging (`.dmg`/`.deb`/`.rpm`/AppImage/`.msix`), not CMake.
- No `generator` field in any preset, and no `-G` pin on Windows — that is the
  fleet rule, not an ewcalc deviation; see
  [Windows Toolchain](https://github.com/OldCrow/standards/blob/main/WINDOWS-TOOLCHAIN.md)
  §3. A hard-coded "Visual Studio 17 2022" survives an in-place upgrade to
  VS 2026 as an empty husk and still resolves to it. The WinUI 3 frontend is
  built by MSBuild against its own `.sln`, so it never depends on which CMake
  generator is selected.
- `frontend` preset: own binaryDir (`build-frontend/`), so toggling
  `EWCALC_BUILD_FRONTEND` never leaves a sticky cache variable in `build/`.

## Platform-Specific Notes

- **macOS:** Xcode (with Swift and SwiftUI support). Minimum deployment target: macOS 13.0. Xcode Command Line Tools suffice for the core libs and tests (no GUI).
- **Linux:** Qt6 base development libraries **plus Qt SVG** (`libqt6svg6` on Debian/Ubuntu). `qt6-base-dev` does not pull Qt SVG in, and without it the sidebar icons vanish silently at runtime, with no error. Install details: `frontend/linux/README.md`. GCC ≥ 12 or Clang ≥ 14.
- **Windows:** toolchain floor, install routes, and the CMake version floor
  are in [WINDOWS-TOOLCHAIN.md §1](https://github.com/OldCrow/standards/blob/main/WINDOWS-TOOLCHAIN.md#1-one-time-setup). ewcalc additionally
  needs the **Windows App SDK workload** for WinUI 3, which the standard does
  not cover.

### Windows toolchain setup

The MSVC environment (one-time setup, Smart App Control, per-session `vcvars64`
activation) follows
[WINDOWS-TOOLCHAIN.md](https://github.com/OldCrow/standards/blob/main/WINDOWS-TOOLCHAIN.md).
`scripts/find-msbuild.ps1` locates MSBuild for the build script and the CMake
frontend target; its header explains the vswhere fallback. A stale `vswhere.exe`
fix is in `frontend/windows/ewcalc-winui/README.md` "Build order".

## Architecture

Three strict layers — each layer only depends on layers below it:

```
frontend/{macos,linux,windows}   ← platform-native UI (SwiftUI / Qt6 / WinUI 3)
         ↓
bridge                           ← plain-C API over ewpresenter (platform-agnostic)
         ↓
ewpresenter                      ← presenter/viewmodel (platform-agnostic C++20)
         ↓
libew                            ← pure calculation library (no UI, no external deps)
```

`bridge` is optional: only the macOS Swift frontend consumes it (Swift cannot
import C++ directly) — Linux and Windows link `ewpresenter` directly.

Header layout, the per-presenter validate/recompute/callback pattern, why
`bridge` exists, and the test framework's macros: `docs/ARCHITECTURE.md`.

## Coding Conventions

The conventions below are scoped per target — the frontends are Swift, C#, and Qt6/C++ respectively, and only the Core rules apply repo-wide.

### Core (libew / ewpresenter / bridge)
- Language, warning flags, `#pragma once`, no external dependencies, and `libew::units` types for every RF quantity: CONTRIBUTING.md "Code style".
- Formatting: no automatic formatter. The C++ is hand-aligned on purpose (tag structs, member blocks, field-by-field mappings, data tables), and clang-format flattens that alignment (rejected after a trial; numbers in `.pre-commit-config.yaml`). Keep the alignment of the code around your change.
- Run `scripts/lint-cpp.sh` and `python -m pre_commit install` locally; they mirror the `static-analysis` and `precommit` CI jobs.

### Frontends

Per-frontend implementation detail — the adapter class per presenter domain,
the C++/CLI interop and native-callback wiring, packaging and startup quirks,
and each frontend's lint script with its deliberate exclusions — lives in
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Read it when working on a
frontend; it is not needed otherwise.

## CI / Validation

Fleet-wide workflow rules (runner budget, bounded parallelism, ISA hazards on
hosted runners, action pinning):
[CI House Style](https://github.com/OldCrow/standards/blob/main/CI-HOUSE-STYLE.md).

Workflow structure, jobs, and permissions: `.github/workflows/`. One gating
rule to keep straight when editing: **packaging, signing, and attestation
steps are gated on tag refs**, and `release` additionally needs all three
frontend builds. A push or PR builds and tests only. This is a deliberate
trade against the runner-budget rule — packaging regressions surface at
release time, and `workflow_dispatch` is the escape hatch for testing them
early. The macOS signing and notarization secrets live in the `release`
environment, which only `main`, `dev/*` and `v*` tags may use: dispatch the
escape hatch from a `dev/*` branch, or the macOS job fails. A push or PR touching only `frontend/<platform>/` (or `bridge/`, macOS)
builds only that front end; the `changes` job decides, and any other path,
tag, dispatch or schedule builds all three. Skip by job `if:`, never `paths:`.

Alone in the fleet, this repo's `main` requires status checks (verified
2026-12-04): "Protect main" requires the three frontend builds and nothing
else. A second ruleset, "Protect main (no bypass)", requires verified
signatures and blocks force-push and deletion on `main`, with no bypass;
"Protect release tags" blocks update and deletion on `v*`. "Protect main"
has a user bypass actor set to `always`, so a direct push reports
`Bypassed rule violations ... 3 of
3 required status checks are expected` and **lands without those checks
having run**. Check a real CI run after pushing; the push's own success is
not evidence. A documentation-only push starts no run at all
(`paths-ignore`), so there is nothing to check after one. The bypass exists
so a minor code edit can land without the three builds: put `[skip ci]` in
its commit message, or the push starts them anyway. PRs merge by
squash (CONTRIBUTING.md); merge commits and rebase-merge are disabled.

## Reading map — load on demand, not preemptively
- Mapping a calculator output to its underlying equation, source, or unit
  convention → `docs/formulas.md`.
- Layer/component detail beyond the summary above (header layout, presenter
  lifecycle, why `bridge` exists, test macros) → `docs/ARCHITECTURE.md`.
  Its band diagram (`docs/architecture-layers.svg`) is VISUAL REFERENCE
  ONLY: it restates the Architecture section and adds no constraint. Update
  it when a layer, frontend, or interop shim is added or removed.
- CMake conventions in depth → [CMake House Style](https://github.com/OldCrow/standards/blob/main/CMAKE-HOUSE-STYLE.md).
- CI workflow conventions in depth → [CI House Style](https://github.com/OldCrow/standards/blob/main/CI-HOUSE-STYLE.md).
- MSVC environment setup, Smart App Control, `vcvars64` activation →
  [WINDOWS-TOOLCHAIN.md](https://github.com/OldCrow/standards/blob/main/WINDOWS-TOOLCHAIN.md).
- What each repo document is for, and how they cross-reference →
  [DOC-CONVENTIONS.md](https://github.com/OldCrow/standards/blob/main/DOC-CONVENTIONS.md).
- Session state, decisions, open questions → `PLAN.md`.

## Open Items
See PLAN.md for current status, in-progress work, and open questions.
