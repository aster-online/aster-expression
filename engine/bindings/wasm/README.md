# Studio WASM interface

The bundler builds a self-contained wasm32-wasi reactor from the native sources and [shared replay](../../../tools/Preview.hpp). Instantiate with an empty import object and call `_initialize()` once.

1. Call `renderFrame(scene,panel,skin,timeMs,flags)` with zero-based catalog indices. The index after the last scene selects dialogue. Return values are 0 for pixels, 1 for host takeover and other values for errors.
2. `buffer()` points to the current tightly packed RGB565 frame. For captions, copy a full A8 slot into `glyphs()`.
3. Call `compose(panel,flags,width,radius,rgb,signal,battery)` on the same panel. A return value of 1 means success. `coverage()` returns the output alpha pointer.
4. Copy the result before another render. Buffers are shared within one instance. The binding assumes serialized calls and the bundled catalog.

Flag bits 0, 1 and 2 enable signal, battery and caption. Bit 3 hides expression details. Bit 4 selects SDF eye rendering in `renderFrame`. Leave it clear for Vector. `compose` ignores the renderer choice. For Pixel skins, bits 8–11 set the design pitch (0 inherits the skin, otherwise 6–12), and bits 12–13 request a black gap of 0–2 panel pixels.
