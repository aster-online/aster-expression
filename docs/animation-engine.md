# Animation and event handling

Use one [ExpressionEngine](../engine/include/aster/ExpressionEngine.hpp) per robot. The host submits an ordered event stream and samples the controller with monotonic milliseconds. The engine creates no threads.

## State and arbitration

1. A local base state opens an epoch. Advance it for a new turn, connection lifecycle or interruption. Use a single increasing sequence per epoch. Stale events, future issue times and time reversal are rejected.
2. Setup, mute, offline, faults, ending, waiting and interruption protect the base pose. Interruption returns to listening after 180 ms. Setup yields the display to the host.
3. The controller holds one overlay. Confirmed motion outranks local reactions, notifications and semantic cues in that order. Notifications require idle. Semantic cues require listening or speaking. Suppressed cues are consumed. Neutral clears a semantic cue. Cancel clears the current overlay. Motor cancellation remains with firmware.
4. The shorter nonzero design duration or supplied TTL limits an overlay from its issue time. An overlay with neither expires on cancellation or state change. Convert remote times to local remaining lifetime before submitting.
5. Base and overlay interpolate independently and blend by strength. Ordinary transitions take 140 ms. Within a turn, listening and speaking can retain the cue. Urgent changes and new epochs discard the old pose. Skipped frames respect actual expiry time.

## Sampling and drawing

[Timeline](../engine/src/animation/Timeline.cpp) resolves the skin and pose. [Layout](../engine/src/layout/Layout.cpp) applies gaze, blink and voice energy. Only speaking and announcements modulate eye height with voice, by at most 8%. [Contours](../engine/src/renderer/Contour.cpp) use five cubic Bézier segments and scanline coverage.

The renderer merges old and new eye bounds, redraws intersecting shapes and clears retired effects against a solid background. A synchronized frame may require zero writes. A failed write forces a full redraw next time. Optional status and frame pixels use a separate [composition pass](integration.md).

## Budget

| Mode | Maximum FPS |
|---|---:|
| Sleep | 3 |
| Idle | 15 |
| Normal | 30 |
| Expressive | 60 |
| Degraded | 12 |

The active cap is the smaller of the mode and hardware limits. Millisecond intervals round up. Call `reportCost` with measured microseconds after a successful draw. Exceeding the frame budget limits animation to 12 FPS until eight consecutive reports fit the budget. Urgent changes may refresh immediately. These are scheduling targets.

A tile uses at most the smaller of the supplied pixel capacity and half the byte budget. The K151 scratch budget is 6,400 bytes. Allow separate space for host buffers, glyphs, DMA and LVGL. See [benchmarks](../tests/benchmarks/README.md).
