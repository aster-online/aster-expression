# Aster Studio

From the repository root, follow the [build instructions](../README.md) and open `build/studio/Aster-Studio.html`. This file embeds the catalog, UI and WebAssembly binary. It runs from a file URL without network access, npm or a development server. Opening `src/index.html` directly bypasses the bundler.

## Review an expression

Select a category or search by ID or by name in any of the five preview languages. Search ignores case and accents. Hover to animate a thumbnail. Click a tile to play it in the preview. Use the arrow keys to move through scenes, Space to play or pause and Escape to exit the expanded view. Drag the timeline to pause at a particular millisecond. **Play dialogue** runs the same scripted events as the native preview. Reduced motion starts paused and disables hover playback.

The slider icon opens **Display settings**. The three Setup pages use their own **Setup eye frame**. The default white shell surrounds only the eyes. A custom frame changes that shell on Setup pages and follows the panel edge in other scenes. Battery, signal, caption and frame start hidden. Expression details include spinners, tears and other accents. A custom frame supports color, 1–5 px width and up to 36 px corner radius, subject to panel geometry. **Eyes only** also hides details. Settings apply to the player and thumbnails for this page session. They do not change firmware.

Studio provides sample signal and battery values, and rasterizes a title into an A8 mask. C++ draws the enabled layers. Three setup examples marked **Host preview** use simulated host artwork and suppress the status and caption overlays. Their codes are illustrative. **Preview language** switches the 46 gallery names, detail titles, captions and three setup pages between English, Simplified Chinese, Japanese, Korean and Spanish. The default follows the Studio interface. Interface controls and explanatory text remain in English or Chinese. IDs stay stable across languages. The browser supplies fonts, so verify glyph coverage and text metrics again on the target device.

During setup, the browser caches the masked page for each canvas and redraws the eye area at the playback time. Changing the panel, scene, language or frame settings rebuilds the page. The code, buttons and labels stay fixed during eye motion. The setup animation is a browser preview and does not measure firmware performance.

## Development

- `python tools/build_studio.py` builds the module and bundles the page.
- `python tools/build_studio.py --ui-only` reuses the last module for UI changes. Rebuild both after changes to C++, catalog IDs, tracks or profiles.
- `python tools/build_studio.py --wasm-only` produces just the binary.
- `node tests/integration/wasm.cjs` checks the bundled module against a native build.

With playwright-core available, run `CHROME_BIN=/path/to/chrome node tests/integration/studio.cjs` from the repository root to check gallery localization, continuous eye motion, cached backgrounds and language changes.

See the [WASM interface](../engine/bindings/wasm/README.md) and [display contract](../docs/display-adaptation.md).
