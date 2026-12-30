# Integrating the engine

Include the repository with `add_subdirectory` and link `aster::expression`. Use the generated table from the same revision as the engine. Validate external input before mapping it to a local track. See [event ordering](animation-engine.md).

## Face-only output

```cpp
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>

using namespace aster;
using namespace aster::assets;

ExpressionEngine face(skin_classic, display_k151, track_idle, track_listening);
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

## Optional display layers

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
