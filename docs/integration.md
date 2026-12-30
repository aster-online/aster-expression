# Integrating the engine

Include the repository with `add_subdirectory` and link `aster::expression`. Use the generated table from the same revision as the engine. Validate external input before mapping it to a local track. See [event ordering](animation-engine.md).

## Embed just the engine

An existing firmware build can vendor the `engine/` directory alone. The source list is relocatable and can be included before `project()`. It defines no targets and needs no network access. The minimum language level is C++17. A C++20 target can use the same sources and keep its compiler settings. CI builds and tests both language levels.

```cmake
include("${CMAKE_CURRENT_LIST_DIR}/engine/sources.cmake")
target_sources(robot PRIVATE ${ASTER_EXPRESSION_SOURCES})
target_include_directories(robot PRIVATE "${ASTER_EXPRESSION_INCLUDE_DIR}")
target_compile_features(robot PRIVATE cxx_std_17)
```

For a K151 host that reserves rows 0–40 and 197–239, copy `display_k151` and set `layout.artwork = {0,41,320,156}` before constructing the engine and renderer. Both must receive the same layout. Keep the generated catalog from this revision. The default Studio skin is `skin_pixel`. Existing native callers keep their explicit choice of skin.

## Face-only output

```cpp
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>

using namespace aster;
using namespace aster::assets;

ExpressionEngine face(skin_pixel, display_k151, track_idle, track_listening);
Renderer renderer(display_k151, caps_k151);
uint16_t scratch[3200];
DisplayOptions options;

bool start(uint64_t now) {
    return face.submit({track_connecting, 1, 1, now}, now);
}

Result tick(uint64_t now, void* context,
            bool (*copyTile)(void*, Rect, const uint16_t*)) {
    Surface output{context, copyTile, scratch, 3200};
    return renderer.draw(face.frame(now, {}, options), output, now);
}
```

Copy each tile before the callback returns. Asynchronous DMA needs its own buffer. See [the native preview](../tools/Preview.hpp) for an example of assembling a full scene surface.

Classic and Amber use `EyeBackend::Vector` by default. Pixel always draws its own cell masks. Select `EyeBackend::Sdf` as the third constructor argument or call `renderer.setBackend(EyeBackend::Sdf)` between draws. A change forces the next draw to refresh the full artwork, even at the same timestamp. The native preview accepts a trailing `--sdf`, for example `build/native/aster-preview k151 classic happy 260 happy.ppm --sdf`.

Call `tick` regularly with monotonic milliseconds. At 16 ms per tick, the 30 FPS target normally alternates between two and three ticks per presentation. Pass `Mode::Expressive` to `draw` for the 60 FPS target. Count actual panel completions separately, since unchanged frames can return `Result::Presented` with no pixel writes.

## Optional display layers

For Pixel skins, set `options.pixelSize` to 6–12 design units or leave it at zero to inherit the skin. Set `options.pixelGap` to 0–2 physical pixels. The gaps occupy the trailing edges inside each cell. Smaller glyphs limit the gap to remain legible. Changing either setting triggers a full artwork refresh, including when the animation clock is paused.

Keep `DisplayOptions` per device. Pass it to `frame` to control expression details and to `Display` for final composition. The host supplies live readings and rasterizes the caption with its own font. The engine places and draws the selected layers.

```cpp
// Configure once, or update when a display preference changes.
void configure() {
    options.signal = true;
    options.battery = true;
    options.caption = false;
    options.decorations = true;
    options.borderWidth = 3;
    options.borderColor = 0x83efdb;
    options.cornerRadius = 18;
}

// Supply a fresh, contiguous RGB565 tile at absolute screen coordinates.
bool finish(Rect tile, uint16_t* pixels, size_t count, int bars, int battery) {
    Display display(*findDisplay("k151"), options);
    return display.compose(tile, pixels, count, {bars, battery});
}
```

Compose once from a clean scene buffer before sending pixels to the panel. The face renderer updates only the eyes and effects. A host that uses partial refresh must also schedule dirty status, title and frame regions, including their old bounds on changes. Rebuild a changed tile from the background and current scene to erase retired layers. Invalidate the renderer when replacing its backing surface. Never blend a new caption over an already composed tile.

## ESP32 integration checklist

- Run animation in the UI task. Read a snapshot of playback energy. Keep motor safety, action authorization and setup in firmware. Prefer degraded rendering under audio load.
- Choose one owner per layer. If LVGL already draws a toolbar or caption, disable the corresponding LVGL element when handing it to `Display`. Keeping the existing LVGL elements is compatible with the default settings.
- K151 artwork spans rows 32 through 197. For a 156-row legacy canvas, copy the panel layout, set `artwork = {0,41,320,156}` and translate global Y by −41 on writes. Convert bounds back for LVGL invalidation. To retain original vertical placement, use 166 rows starting at 32. Status, caption and border require a surface covering their own coordinates.
- Setup owns the screen. Pass the hidden frame to the renderer or call `invalidate` before resuming. Keep an existing display path available during validation. Check memory, RGB order, clipping, redraw cost, audio gaps and interruption latency on hardware.

A future server hint can carry an authorized semantic ID, strength, remaining lifetime, session and turn. Validate device and session locally. Keep state, ordering, motion and coordinates under device control. The library makes no firmware or wire protocol changes.
