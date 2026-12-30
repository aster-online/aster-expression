# Architecture

Aster shares a catalog and a C++17 engine across native and browser targets. Each robot owns its controller, renderer and style. Immutable tracks and profiles can be shared. The host serializes events, supplies a monotonic clock and handles device I/O.

```mermaid
flowchart TB
    A[Scenes, tracks, skins and panels] --> B[Python validation and code generation]
    B --> T[Read-only C++ catalog]
    T --> C[ExpressionEngine]
    E[Local events and controls] --> C
    C --> R[Layout and RGB565 renderer]
    R --> D[Optional Display compositor]
    H[DisplayOptions and host readings] --> D
    D --> N[Native surface]
    D --> W[Studio WASM preview]
```

## Responsibilities

| Component | Owns |
|---|---|
| [Assets](expression-spec.md) | Meaning, timing, shape, palette, display slots and capability limits |
| [Engine](animation-engine.md) | Arbitration, transitions, bounds, vector drawing and output budgets |
| [Display](display-adaptation.md) | Visibility, placement, panel masks, status icons, glyph blending and frame geometry |
| [Studio](../studio/README.md) | Browser controls, locale, timeline, sample data and host page illustrations |
| Device adapter | Physical readings, text and fonts, display driver, input events, authorized motion and setup |
| Server adapter | Device identity, conversation and optional short-lived semantic hints |

The device and server adapters are integration targets. The engine has no dependency on LVGL, ESP-IDF, network access, Python or an inference runtime. The native preview and WASM share [event replay](../tools/Preview.hpp). Each seek reconstructs the scene from its start so jumping backward is deterministic.

Parametric eyes, gaze and blinking draw inspiration from projects such as RoboEyes. The implementation has its own layout, contours and renderer. It has no RoboEyes source dependency.

## Release boundaries

Pin engine and generated assets together for a device build. The portable Studio bundle embeds matching assets. The optional Python emotion package exposes a label contract and has its own release cycle. See [integration](integration.md) and [future work](extensions.md).
