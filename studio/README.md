# Aster Studio

[Open Studio online](https://aster-online.github.io/aster-expression/) or [jump to the alarm](https://aster-online.github.io/aster-expression/#alarm). The URL fragment can be any scene ID, such as `#curious` or `#cuddle`.

Follow the [offline build instructions](#build-studio-offline) and open `build/studio/Aster-Studio.html`. This file embeds the catalog, UI and WebAssembly binary. It runs from a file URL without network access, npm or a development server. Opening `src/index.html` directly bypasses the bundler.

## Review an expression

Select a category or search by ID or by name in any of the five preview languages. Search ignores case and accents. Hover to animate a thumbnail. Click a tile to play it in the preview. Use the arrow keys to move through scenes, Space to play or pause and Escape to exit the expanded view. Drag the timeline to pause at a particular millisecond. **Play dialogue** runs the same scripted events as the native preview. Reduced motion starts paused and disables hover playback.

The slider icon opens **Display settings**. The three Setup pages use their own **Setup eye frame**. The default white shell surrounds only the eyes. A custom frame changes that shell on Setup pages and follows the panel edge in other scenes. Battery, signal, caption and frame start hidden. Expression details include spinners, tears and other accents. A custom frame supports color, 1–5 px width and up to 36 px corner radius, subject to panel geometry. **Eyes only** also hides details. Settings apply to the player and thumbnails for this page session. They do not change firmware.

Studio provides sample signal and battery values, and rasterizes a title into an A8 mask. C++ draws the enabled layers. Three setup examples marked **Host preview** use simulated host artwork and suppress the status and caption overlays. Their codes are illustrative. **Preview language** switches the 46 gallery names, detail titles, captions and three setup pages between English, Simplified Chinese, Japanese, Korean and Spanish. The default follows the Studio interface. Interface controls and explanatory text remain in English or Chinese. IDs stay stable across languages. The browser supplies fonts, so verify glyph coverage and text metrics again on the target device.

During setup, the browser caches the masked page for each canvas and redraws the eye area at the playback time. Changing the panel, scene, language or frame settings rebuilds the page. The code, buttons and labels stay fixed during eye motion. The setup animation is a browser preview and does not measure firmware performance.

## Expression wall

Choose **Expression wall** in the header or use the grid icon on a phone. The wall plays all 46 scenes. Only visible and nearby tiles redraw. Pause the wall to compare the same poses across skins. Select any tile to open it in the player, or press Escape to return. Reduced motion starts the wall paused.

Share a wall with `#wall/pixel`, `#wall/classic` or `#wall/amber`. To share one expression and skin, use its scene ID followed by the skin, such as `#curious/amber`.

## Pixel skin

Studio opens with **Pixel** and an 8 × 8 grid pitch on K151. Use **Block size** to adjust the pitch from 6 to 12 design units. **Black gap** adds 0, 1 or 2 black pixels within that pitch. The readouts show the effective eye settings on the selected panel. Compact panels and setup avatars may map two slider positions to the same pitch. Small cells cap the gap to preserve at least two lit pixels when possible. Reset in Display settings restores 8 and 0. Positions and sizes change in discrete steps. Blinks retain a solid horizontal line, and the question mark stays fixed. Classic and Amber restore the previous smooth backend and comparison controls.

The setup mock uses block eyes with the same palette. Labels, setup controls, panel masks and display chrome retain their original resolution.

## Compare eye renderers

Choose **Vector** (default), **SDF** or **Compare** in the preview toolbar. Compare draws Vector on the left and SDF on the right at the same timestamp. Drag the divider across an eye or pause and use **3×** to inspect individual pixels. Try a blink, a rounded eye and a curved eyelid. Effects and display layers stay the same. The three host-owned setup pages have no renderer controls.

Compare starts a benchmark for the current scene, panel, skin and expression details. **Benchmark** repeats it in any engine view. Each backend renders 240 timestamps across the entire timeline, in alternating batches of 12 after warm-up. The bars show mean milliseconds per frame. The percentage is time saved relative to the slower backend. Changing any benchmark input invalidates the old result.

Timing includes the WASM call, replay, buffer clear and full RGB565 face drawing. It excludes display composition, browser image conversion, Canvas, pacing and panel transfer. Run several times in a foreground tab when differences are small. Use the [native benchmark](../tests/benchmarks/README.md) for partial redraws and measure actual display throughput on the device.

## Build Studio offline

With Python 3.13 and [uv](https://docs.astral.sh/uv/), run these commands from the repository root.

```sh
uv venv --python 3.13
source .venv/bin/activate
uv pip install -e '.[dev,studio]'
python tools/build_studio.py
```

Open `build/studio/Aster-Studio.html` directly in a browser. This file embeds the engine, catalog and interface. Studio starts in English. The footer switches the interface to Chinese. Preview titles and captions also support Japanese, Korean and Spanish.

## Make an expression

Edit a [scene and its animation track](../docs/expression-spec.md) under [assets](../assets). For new scenes, update [gallery order](src/gallery/order.json) and [translations](../locales). Regenerate the catalog before rebuilding either target.

```sh
cmake -S . -B build/native
python tools/validate_assets.py
python tools/compile_assets.py
python -m unittest discover -s tests
cmake --build build/native
ctest --test-dir build/native --output-on-failure
python tools/compare_reference.py --quick
python tools/build_studio.py
node tests/integration/wasm.cjs
```

The final check compares the embedded WASM with the native preview. See [capturing the GIFs](#capturing-the-gifs) to refresh the skin comparison and all three walls.

## Capturing the GIFs

Build Studio first. With FFmpeg on the path and `playwright-core` available to Node, run `CHROME_BIN=/path/to/chrome node tools/render_wall.cjs` from the repository root. The script opens the offline bundle and renders all three skins from the same clock. It writes `docs/skins.gif` and the three `docs/*-wall.gif` files. The GIFs are README previews. Studio renders each tile locally without downloading the GIFs.

## Publishing

The [Pages workflow](../.github/workflows/studio.yml) tests the native engine and checks WASM output before publishing on pushes to `main`. Only the bundled page is copied to `build/site/index.html`. The site needs no server application. For a fork, enable GitHub Actions as the Pages source and update the repository guard and documentation links.

## Development

- `python tools/build_studio.py` builds the module and bundles the page.
- `python tools/build_studio.py --ui-only` reuses the last module for UI changes. Rebuild both after changes to C++, catalog IDs, tracks or profiles.
- `python tools/build_studio.py --wasm-only` produces just the binary.
- `node tests/integration/wasm.cjs` checks the bundled module against a native build.

With playwright-core available, run `CHROME_BIN=/path/to/chrome node tests/integration/studio.cjs` from the repository root to check renderer switching, split view, benchmark changes, gallery localization, continuous eye motion, cached backgrounds and language changes.

See the [WASM interface](../engine/bindings/wasm/README.md) and [display contract](../docs/display-adaptation.md).
