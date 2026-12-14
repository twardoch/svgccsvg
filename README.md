---
this_file: README.md
---

# svgccsvg

Crop an SVG to its actual ink. Reads SVG from stdin, measures where the painted pixels are, and writes a tightly-cropped SVG to stdout.

## The problem it solves

Color font tools (FontLab, Glyphs, and others) generate SVG glyph files whose canvas matches the font's full em-square — a fixed box sized to the ascender/descender height. The actual artwork floats somewhere inside that box, surrounded by empty space.

This "floating glyph" problem breaks color font pipelines: compositors and renderers that rely on the SVG's declared dimensions get the wrong bounding box.

`svgccsvg` fixes it. It renders the SVG onto an invisible recording surface using librsvg and Cairo, measures the exact ink extents, then re-renders to a new SVG surface sized to just the artwork.

## Usage

Pipe SVG in, get cropped SVG out:

```sh
cat glyph.svg | svgccsvg > glyph_cropped.svg
```

Or inline:

```sh
echo '<svg width="100" height="100"><circle cx="50" cy="50" r="40" fill="red"/></svg>' \
  | svgccsvg > circle_cropped.svg
```

The output SVG's `width` and `height` match the ink bounding box exactly. The viewport is shifted so the artwork starts at (0, 0).

## What it does, step by step

1. Reads the entire SVG from stdin.
1. Parses it with **librsvg** to extract declared dimensions and viewBox.
1. Renders to an invisible **Cairo recording surface** — a surface that tracks every drawing operation without producing pixels. This gives the exact ink extents without allocating a full raster buffer.
1. Measures the ink bounding box via `cairo_recording_surface_ink_extents`.
1. Creates a new **Cairo SVG surface** sized to the ink box, translates the coordinate origin so the ink starts at (0, 0), and re-renders the original SVG into it.
1. Writes the output SVG to stdout.

If the SVG has no ink (blank canvas), the original dimensions are preserved unchanged.

## SVG format notes

SVG files can describe their size in several ways:

- **`width`/`height` attributes** in pixel units — the most straightforward case.
- **`viewBox` attribute** — a logical coordinate system that maps to the displayed size. An SVG can have a viewBox without explicit pixel dimensions.
- **Neither** — in this case `svgccsvg` cannot determine the size and exits with an error.

`svgccsvg` handles all three cases via librsvg's intrinsic dimension API. If both width/height and viewBox are present, width/height takes precedence for the initial render.

## Build

Requires: CMake 3.x+, C++17 compiler, librsvg 2.x, Cairo 1.x.

### macOS

```sh
brew install librsvg cairo cmake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix dist
```

### Linux

```sh
sudo apt install librsvg2-dev libcairo2-dev cmake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix dist
```

### Windows (MSYS2 MinGW shell)

See [DEPENDENCIES.md](DEPENDENCIES.md) for the full package list, then:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix dist
```

## Testing

```sh
ctest --test-dir build --output-on-failure
```

## License

Apache-2.0
