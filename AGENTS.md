# brothemes: Agent Guide

## Role & API Surface
- **Role**: Standalone C++20 color math, contrast adjustment (WCAG 2.1 default + APCA), unified theme schema, and multi-format theme importer/exporter (iTerm2, Windows Terminal, Alacritty, kitty, Ghostty, Base16/Base24, VS Code).
- **Namespace**: `bro::themes` (umbrella header `<brothemes/themes.h>`).
- **JS API status**: Ships optional `brothemes_api` (`BROTHEMES_ENABLE_API`, `ON` top-level / `OFF` embedded), exposing `bro.themes` via `<brothemes/api.h>` and `src/api/`.
- **Consumers**: `bro` (`bro.themes` and terminal theming) and standalone C++20 apps.

## Build & Test
```bash
# Linux / macOS (Ninja)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure

# Windows (MSVC / Visual Studio 2022)
cmake -B build
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```
- When `BROTHEMES_ENABLE_API=ON` and `BRASS_HOST_BACKEND` is set, ctest also runs `brothemes_test_api` and `brothemes_test_api_gc_stress` (`BRONZE_GC_STRESS=1;BRONZE_GC_POISON=1`).

## CMake Targets & Options
- **Targets**: `brothemes` (`brothemes::brothemes`), `brothemes_api` (optional), `brothemes_bpk` (internal archive codec), `brothemes_pack` (tool).

| Option | Default | Purpose |
|--------|---------|---------|
| `BROTHEMES_BUILD_TESTS` | `ON` top-level / `OFF` embedded | Build ctest suite |
| `BROTHEMES_BUILD_TOOLS` | `ON` top-level / `OFF` embedded | Build `brothemes_pack` |
| `BROTHEMES_ENABLE_API` | `ON` top-level / `OFF` embedded | Build `brothemes_api` (`bro.themes`) |
| `BROTHEMES_COVERAGE` | `OFF` | gcov instrumentation (GCC/Clang, top-level only) |

## Dependencies
- Core `brothemes` library: zero external dependencies (C++20 standard library only).
- Optional `brothemes_api`: resolves `bronze` (`GITHUB wlejon/bronze`, `bronze_runtime_shared`, pulling `brass`) via `cmake/bro_deps.cmake` (existing target → sibling `../<name>` → GitHub `main` head; no git submodules or commit pins).

## Directory Map
- `include/brothemes/`: public headers (`themes.h`, `color.h`, `color_spaces.h`, `theme.h`, `contrast.h`, `format.h`, `api.h`).
- `src/`: core color/contrast/theme logic, `src/formats/` (7 format parsers/serializers), and `src/api/` (`brothemes_api`).
- `tools/pack/`: `brothemes_bpk` archive codec and `brothemes_pack` tool.
- `tests/`: 8 core C++ tests (including 724-scheme oracle `test_schemes_oracle`), `tests/data/iterm2-color-schemes.bpk`, and `brothemes_test_api`.
- `docs/reference.md`: color spaces, formats, WCAG/APCA reference, and test suite.

## Invariants
- Keep every source and documentation file strictly under 1,000 lines; decompose oversized files.
- Edit sibling dependencies in `../bronze` or `../brass`, never inside a build tree's `_deps/<name>-src`.
- Keep core `brothemes` dependency-free (no `bronze`, `brass`, or platform GUI dependencies).
- Keep WCAG 2.1 as the default contrast algorithm for `adjust_contrast` / `adjust_palette_contrast`.
- Tests must fail via non-zero exit codes without relying on `assert()`, so Release builds check all invariants.
