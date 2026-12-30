# Display profiles

Select geometry independently of skin and [hardware budgets](../assets/capabilities). Profiles use upright logical pixels with the origin at the upper left. Rectangles use `[x,y,width,height]` with exclusive right and bottom edges. Drivers handle rotation, mirroring, offsets, row stride, color order and alignment.

| Profile | Dimensions | Outline |
|---|---|---|
| [K151](../assets/displays/k151.json) | 320 × 240 | Landscape |
| [Square](../assets/displays/square.json) | 240 × 240 | Square |
| [Round](../assets/displays/round.json) | 240 × 240 | Circle |
| [Portrait](../assets/displays/portrait.json) | 172 × 320 | Rounded rectangle |
| [Cutout](../assets/displays/cutout.json) | 320 × 240 | Rounded rectangle with two rectangular exclusions |
| [AI Passport](../assets/displays/passport.json) | 240 × 320 | Portrait, rounded corners |
| [StickS3 and StickC Plus2](../assets/displays/stick.json) | 135 × 240 | Portrait |
| [AtomS3R](../assets/displays/atom.json) | 128 × 128 | Square |
| [Cardputer-Adv](../assets/displays/cardputer.json) | 240 × 135 | Landscape |
| [SenseCAP Watcher](../assets/displays/watcher.json) | 412 × 412 | Circle, radius 206 |

CoreS3, Core2 v1.1, ESP32-S3-BOX-3 and the LCKFB ESP32-S3 landscape preview reuse the K151 geometry. The two Stick devices share a 129 × 74 face slot. Atom uses the minimum 124 × 71 slot, with indicators above the eyes. Watcher keeps the corners of the face slot inside the circular aperture. Select the display independently of the hardware driver and memory budget.

![Connecting across ten display profiles](display-profiles.png)

## Geometry

Scale the 248 × 142 design area uniformly to fit the face slot. The K151 slot `[27,48,266,142]` places eye centers at (95,119) and (225,119). At rest each eye is 86 pixels wide, leaving 25 pixels of horizontal travel on either side. [Layout](../engine/src/layout/Layout.cpp) computes rotated bounds, preserves a three-unit gap, scales oversized poses together and maps gaze to the remaining travel.

The validator checks four disjoint visible slots. `face` covers eye travel. `indicator` holds corner effects such as the connecting spinner. `status` holds signal and battery. `caption` holds glyph coverage. Optional `artwork` contains the first two slots and stays clear of the latter two. Without artwork, compact effects fit local bounds. The current minimum face scale is 0.5.

## Display options

[DisplayOptions](../engine/include/aster/Display.hpp) selects the layers independently of readings. The default draws eyes and their decorations. Set `decorations=false` to remove the accents while keeping the eye motion. Signal, battery and caption default to hidden. A border width of zero disables the stroke. The compositor accepts 1–5 px strokes in RGB24, quantized to RGB565. Set both width and corner radius to zero for the native outline. A requested radius of up to 36 px can increase rounding. It cannot expose hidden pixels on a physical panel. The frame follows cutouts.

Supply `Status` with 0–4 signal bars, 0–100 percent charge and an optional row-major 8-bit opacity mask exactly the size of the caption slot. Negative values hide unknown readings. Missing or short text buffers suppress the caption. The host shapes and fits text. The compositor applies the ink color and mask. Optional output alpha requires one byte per tile pixel.

## Setup pages

The host takes over the entire page. Studio reads optional `setup.wait`, `setup.qr` and `setup.result` rectangles from each display profile. The validator checks for overlaps, a square code region and at least two pixels of clearance from the panel edge and cutouts. The eye shell includes the orange dot. Its border never extends around the screen. The code symbol has no payload and stays fixed as the eyes move.

| Profile | Layout in Studio |
|---|---|
| K151 | A 110 × 78 avatar on entry and confirmation, and a 70 × 50 avatar beside the 198 px code |
| Portrait | Stacked 44 px buttons on entry, a centered 148 px code and two 40 px buttons below |
| Square | Compact header above a centered 144 px code |
| Round | A centered avatar and 128 px code, with the action row inset from the curved edge |
| Cutout | Title left of the top notch, 168 px code on the left, actions clear of the right cutout |

The compact Atom mockup uses an 84 px placeholder for its code to leave room for the avatar and two actions. The placeholder is for Studio layout testing only. Validate real pairing codes separately on hardware.

All setup pages use the same 110:78 shell proportions, rounded to whole pixels. The entry and confirmation pages share a size, with a smaller avatar next to the stationary code. These are host layout proposals. The current K151 firmware uses its original 184 × 84 and 97 × 55 shells. The native face engine yields all three pages to the host.

When adding a profile, validate and regenerate the catalog, then run native, browser and on-panel checks. Review moving bounds, long labels, missing glyphs, bezel occlusion and partial refresh. See [integration](integration.md) for the legacy canvas.
