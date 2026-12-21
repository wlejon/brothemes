# brothemes Reference

Technical reference for brothemes' color model, color spaces, unified theme schema, format importers/exporters, contrast algorithms, layout, and test suite.

## Color Model & Color Spaces

### Unified color types (`color.h`)

- **Types**: 8-bit per channel RGBA (`Color`) and floating-point RGBA (`ColorF`).
- **Parsing & formatting**:
  - Hex strings: `#rgb`, `#rgba`, `#rrggbb`, `#rrggbbaa`, `0x...`, and bare hex.
  - CSS functions: `rgb(...)`, `rgba(...)`, `hsl(...)`, and `hsla(...)`.
  - Standard named ANSI colors: `red`, `bright_blue`, `gray`, etc.

### Perceptual & physical color spaces (`color_spaces.h`)

Full bidirectional conversions plus sRGB in-gamut verification and hue-preserving gamut fitting:

- **sRGB** (IEC 61966-2-1 piecewise transfer function) and **Linear sRGB**.
- **CIE 1931 XYZ** (D65 standard illuminant) and **CIE $L^*a^*b^*$** (CIELAB D65).
- **Oklab** (Björn Ottosson's perceptual color space) and **Oklch** (cylindrical lightness $L$, chroma $C$, hue angle $h^\circ$).
- **HSL** and **HSV**.

## Unified Theme Schema (`theme.h`)

`bro::themes::Theme` provides a normalized representation across all imported formats:

- **ANSI palette (`AnsiPalette`)**: Full 16-color palette (normal `0..7` and bright `8..15`) with both named and indexed accessors.
- **UI colors (`UiColors`)**: `background`, `foreground`, `cursor`, `cursor_text`, `selection_background`, `selection_foreground`, `border`, `status_bar`, `line_number`, `active_line`, `match_highlight`, `search_match`, `tab_bar`, `split_divider`.
- **Syntax colors (`SyntaxColors`)**: `comment`, `string`, `keyword`, `number`, `function`, `type`, `variable`, `constant`, `operator_color`, `punctuation`, `error`, `warning`, `info`, `hint`, `markup_heading`, `markup_link`, `markup_code`.
- **Metadata (`ThemeMetadata`)**: `name`, `author`, `description`, `is_dark`.
- **Normalization**: Synthesizes missing UI or syntax colors from ANSI/UI fallbacks so every slot carries a valid, consistent value.

## Supported Theme Formats (`format.h`)

`import_theme`, `export_theme`, `load_theme_file`, and `save_theme_file` support automatic format detection by file extension and content inspection across:

| Format | Details |
|--------|---------|
| **iTerm2** | `.itermcolors` XML plist property list parser and serializer |
| **Windows Terminal** | JSON scheme format and full settings `schemes` array |
| **Alacritty** | TOML `[colors.*]` and legacy YAML syntax |
| **kitty** | `kitty.conf` key-value syntax with full color and UI options |
| **Ghostty** | Ghostty theme syntax (`palette = <i>=<color>`, cursor, selection) |
| **Base16 & Base24** | YAML and JSON mapping `base00`..`base0F` / `base17` to semantic slots and ANSI colors |
| **VS Code** | Theme JSON `colors` dictionary and `tokenColors` scopes with comment stripping |

## Contrast Algorithms & Adjustment (`contrast.h`)

### WCAG 2.1 (default & recommended)

- Computes relative luminance and contrast ratio:

$$CR = \frac{L_1 + 0.05}{L_2 + 0.05} \in [1, 21]$$

- Reports compliance tiers (`Fail`, `AaLarge`, `AaNormal`, `AaaNormal`) via `wcag_level`, contrast ratios via `wcag_contrast_ratio`, and boolean checks via `meets_wcag_aa` and `meets_wcag_aaa`.
- Formal W3C Recommendation, open and unencumbered for commercial and open-source software. Used by default in `adjust_contrast` and `adjust_palette_contrast`.

### APCA (W3C Silver / WCAG 3 candidate)

- Computes signed perceptual contrast $L_c$ (`apca_contrast`, `apca_contrast_abs`) with dark/light polarity curves and black-level soft clamping.
- Developed by Andrew Somers / Myndex Research as an experimental WCAG 3 candidate.
- **Licensing note**: "APCA" is a registered trademark of Myndex Research, and its reference code carries Myndex licensing restrictions. Provided in brothemes for evaluation and comparison; applications requiring unencumbered open-source licensing should use WCAG 2.1.

### Automatic minimum-contrast adjustment

- `adjust_contrast`: When foreground contrast against a background falls below a target ratio (e.g., `4.5:1`), solves for target lightness in Oklch space while strictly preserving perceived hue ($h$) and staying within sRGB gamut bounds.
- `adjust_palette_contrast(theme, min_wcag_ratio)`: Batch-adjusts all ANSI, foreground, and syntax tokens against `ui.background`.

## Repository Layout

```text
include/brothemes/
  themes.h          Main umbrella header
  color.h           Color, ColorF, hex, rgb/hsl, ANSI parsing & formatting
  color_spaces.h    LinearRgb, Xyz, Lab, Oklab, Oklch, Hsl, Hsv conversions
  theme.h           AnsiPalette, UiColors, SyntaxColors, ThemeMetadata, Theme
  contrast.h        WCAG 2.1, APCA, adjust_contrast, adjust_palette_contrast
  format.h          ThemeFormat, import_theme, export_theme, load_theme_file, save_theme_file
  api.h             Bronze JavaScript API registration entry point for bro.themes
src/
  color.cpp         Parsing, formatting, conversion implementation
  color_spaces.cpp  Mathematical color space transforms and gamut mapping
  theme.cpp         Theme normalization and helpers
  contrast.cpp      WCAG 2.1, APCA reference calculations, Oklch contrast solver
  format.cpp        Format dispatcher and auto-detection
  formats/          Parsers and serializers for iTerm2, Windows Terminal, Alacritty,
                    Kitty, Ghostty, Base16/Base24, and VS Code
  api/              Bronze JavaScript binding (brothemes_api, bro.themes)
tests/
  test_color.cpp          Color & ColorF unit tests
  test_color_spaces.cpp   Color space roundtrips and reference points
  test_contrast.cpp       WCAG 2.1 & APCA reference test vectors
  test_adjustment.cpp     Automatic contrast adjustment and hue preservation
  test_formats.cpp        Direct format import/export roundtrips and file load/save
  test_matrix.cpp         Cross-format matrix tests with popular schemes
  test_schemes_oracle.cpp Differential oracle over all 724 schemes from the archive
  test_pack.cpp           Archive codec unit tests
  test_themes_api.cpp     Bronze JS API (bro.themes) binding tests
  test_themes_api_gate.cpp Bronze JS API access-gate tests
tools/pack/
  bpk.h, bpk_*.cpp        Archive codec: LZ77 over a 1 MiB window + canonical Huffman
  pack_schemes.cpp        brothemes_pack: rebuild / list / extract the oracle archive
```

## Platforms & CMake Options

Platform support is verified in CI with zero external dependencies (C++20 standard library only):

| Platform | Compiler | Verification |
|----------|----------|--------------|
| **Linux** (x86-64, AArch64) | GCC 12+, Clang 16+ | Release, Debug, gcov coverage |
| **Windows** (x86-64) | MSVC 2022+ | Release, Debug CRT |
| **macOS** (Apple Silicon, Intel) | Apple Clang | Release |

### JavaScript binding dependencies

The optional Bronze JS binding (`BROTHEMES_ENABLE_API`) requires [bronze](https://github.com/wlejon/bronze) and [brass](https://github.com/wlejon/brass). There are no git submodules; CMake resolves them via `cmake/bro_deps.cmake` in order: existing target, sibling checkout at `../<name>` (or `-DFETCHCONTENT_SOURCE_DIR_<NAME>=<path>`), then the head of the sibling's `main` branch fetched at configure.

### CMake options

| Option | Default | Purpose |
|--------|---------|---------|
| `BROTHEMES_BUILD_TESTS` | `ON` top-level / `OFF` embedded | Build the ctest suite |
| `BROTHEMES_BUILD_TOOLS` | `ON` top-level / `OFF` embedded | Build `brothemes_pack` offline maintenance tool |
| `BROTHEMES_ENABLE_API` | `ON` top-level / `OFF` embedded | Build Bronze JavaScript API binding (`bro.themes`) |
| `BROTHEMES_COVERAGE` | `OFF` | Enable gcov coverage instrumentation on GCC/Clang (top-level only) |

## Test Suite & Differential Oracle

Every test is a real ctest executable compiled without `assert()` reliance so all invariants run in Release builds:

| Test | Coverage |
|------|----------|
| `test_color` | RGBA parsing (hex, CSS rgb/hsl, ANSI names), formatting, float conversions |
| `test_color_spaces` | sRGB, Linear sRGB, XYZ, CIELAB, Oklab, Oklch, HSL, HSV round-trips and gamut fitting |
| `test_contrast` | WCAG 2.1 relative luminance and APCA reference test vectors |
| `test_adjustment` | Automatic minimum-contrast solver and Oklch hue preservation |
| `test_formats` | Direct import/export round-trips and file load/save across all supported formats |
| `test_matrix` | Cross-format matrix tests with Dracula, Solarized, Nord, Monokai, One Dark, Gruvbox, Tokyo Night, and Catppuccin |
| `test_schemes_oracle` | Differential oracle round-tripping all 724 schemes from the bundled archive |
| `test_pack` | Archive codec verification (LZ77 windowing and canonical Huffman compression) |
| `brothemes_test_api`, `brothemes_test_api_gc_stress` | Bronze JS binding (`bro.themes`) tests and GC stress/poison pass (when `BROTHEMES_ENABLE_API=ON` and `BRASS_HOST_BACKEND` is available) |

### Bundled archive & zero skips

- **Multi-format differential oracle**: Round-trips all 724 themes from upstream `iTerm2-Color-Schemes` across Windows Terminal, Kitty, Ghostty, Alacritty, and iTerm2 plist formats.
- **In-repo compressed archive**: All 2,899 upstream scheme files (~9.7 MB uncompressed) ship byte-for-byte inside a 0.5 MB archive at `tests/data/iterm2-color-schemes.bpk`, decompressed on the fly by `tools/pack`.
- **Zero skips**: Every test runs offline and self-contained with zero network skips and zero platform skips on Linux, Windows, and macOS.
