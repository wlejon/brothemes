# brothemes

[![CI](https://github.com/wlejon/brothemes/actions/workflows/ci.yml/badge.svg)](https://github.com/wlejon/brothemes/actions/workflows/ci.yml)

Standalone C++20 color scheme and theme engine for terminals, editors, and desktop UIs. Zero external dependencies, building cleanly on Linux, Windows, and macOS.

Part of the [Bro ecosystem](https://github.com/wlejon/bro/blob/main/docs/ecosystem.md): [bro](https://github.com/wlejon/bro) links it for terminal theming and real-time contrast enforcement, exposing `brothemes_api` at `bro.themes`.

Embeds standalone into any C++20 project without depending on `bro` or `bronze`.

## Quick Start

```cpp
#include <brothemes/themes.h>
#include <iostream>

using namespace bro::themes;

int main() {
    auto theme = load_theme_file("dracula.json");  // auto-detects format
    if (!theme) return 1;

    float cr = wcag_contrast_ratio(theme->ui.foreground, theme->ui.background);
    float apca = apca_contrast(theme->ui.foreground, theme->ui.background);
    std::cout << "WCAG: " << cr << ":1 | APCA Lc: " << apca << "\n";

    // Boost ANSI, foreground, and syntax tokens to WCAG AA (4.5:1) in Oklch
    adjust_palette_contrast(*theme, 4.5f);

    // Export to Ghostty (or Alacritty, Kitty, iTerm2, Windows Terminal, etc.)
    std::cout << export_theme(*theme, ThemeFormat::Ghostty) << "\n";
}
```

## Highlights

- **Unified color & space math**: 8-bit (`Color`) and float (`ColorF`) RGBA parsing/formatting (hex, CSS `rgb`/`hsl`, ANSI names), plus bidirectional sRGB, Linear sRGB, XYZ (D65), CIELAB, Oklab, Oklch, HSL, and HSV conversions with hue-preserving sRGB gamut fitting.
- **Normalized theme schema**: `bro::themes::Theme` unifies the 16-color ANSI palette, 14 semantic UI colors, syntax tokens, and metadata, synthesizing missing slots from sensible fallbacks.
- **7 theme formats with auto-detection**: Import and export iTerm2 (`.itermcolors`), Windows Terminal, Alacritty (TOML & YAML), kitty, Ghostty, Base16/Base24, and VS Code JSON themes.
- **Real-time contrast adjustment**: WCAG 2.1 contrast ratios and compliance tiers (default, unencumbered W3C standard), APCA $L_c$ evaluation, and Oklch hue-preserving automatic minimum-contrast adjustment.
- **Offline oracle verification**: Verified in CI across Linux (GCC/Clang), Windows (MSVC), and macOS (Apple Clang) with zero skips, round-tripping 724 bundled themes across formats.

## Building

The core library requires only the C++20 standard library. There are no git submodules.

```bash
# Linux / macOS (Ninja)
cmake -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
ctest --test-dir build-release --output-on-failure

# Windows (MSVC / Visual Studio 2022)
cmake -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Embedding in CMake

Link `brothemes::brothemes` via `add_subdirectory()` (or `bro_dependency(brothemes ...)` in Bro projects):

```cmake
add_subdirectory(path/to/brothemes)
target_link_libraries(my_app PRIVATE brothemes::brothemes)
```

CMake options:

| Option | Default | Purpose |
|--------|---------|---------|
| `BROTHEMES_BUILD_TESTS` | `ON` top-level / `OFF` embedded | Build the ctest suite |
| `BROTHEMES_BUILD_TOOLS` | `ON` top-level / `OFF` embedded | Build `brothemes_pack` |
| `BROTHEMES_ENABLE_API` | `ON` top-level / `OFF` embedded | Build Bronze JS binding (`bro.themes`) |
| `BROTHEMES_COVERAGE` | `OFF` | Enable gcov coverage on GCC/Clang (top-level only) |

When `BROTHEMES_ENABLE_API` is enabled, [bronze](https://github.com/wlejon/bronze) and [brass](https://github.com/wlejon/brass) resolve via `cmake/bro_deps.cmake`.

## Documentation

- [docs/reference.md](docs/reference.md): color spaces, unified theme schema, format specs, WCAG 2.1 vs APCA algorithms and licensing notes, repository layout, and oracle test suite.

## License

MIT; see [LICENSE](LICENSE).

- **Test data**: `tests/data/iterm2-color-schemes.bpk` bundles [iTerm2-Color-Schemes](https://github.com/mbadolato/iTerm2-Color-Schemes) (MIT, `tests/data/iterm2-color-schemes.LICENSE`), read only by tests.
- **Standards**: WCAG 2.1 is the default, unencumbered W3C standard; see [docs/reference.md](docs/reference.md#apca-w3c-silver--wcag-3-candidate) for APCA trademark and licensing notes.
