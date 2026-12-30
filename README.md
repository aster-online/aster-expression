# Aster Expression

**Animated robot eyes for small displays.** Preview a blink, a sideways glance or a ringing alarm in your browser, then render the same motion on an RGB565 display with C++17.

**[Open Aster Studio ↗](https://aster-online.github.io/aster-expression/)** · [Firmware integration](docs/integration.md) · [Studio guide](studio/README.md) · [简体中文](README.zh-CN.md)

[![Pixel eyes looking curious, smiling at a head pat, waking to an alarm and winking. Open Aster Studio.](docs/pixel-gallery.gif)](https://aster-online.github.io/aster-expression/)

[Curious](https://aster-online.github.io/aster-expression/#curious) · [Head pat](https://aster-online.github.io/aster-expression/#cuddle) · [Alarm](https://aster-online.github.io/aster-expression/#alarm) · [Proud](https://aster-online.github.io/aster-expression/#proud)

## Try it in your browser

Studio runs the C++ renderer through WebAssembly. The gallery includes **43 animations** and **3 simulated setup screens**. No account, device or server connection is required after the page loads.

- **Start with Pixel.** The K151 preview opens with solid 8 × 8 cells. Set **Black gap** to **1 px** for a dot-matrix look, or change **Block size** to tune the silhouette.
- **[Play a conversation](docs/dialogue.gif).** Select **Play dialogue** to see connection, listening, thinking, speech and interruption in 7.4 seconds. Voice energy is simulated. Press Space to pause and drag the timeline to inspect a frame.
- **[Compare smooth edges](docs/native-frames.png).** Switch to Classic or Amber, choose **Compare** and drag the divider. **Benchmark** times the Vector and SDF renderers in your browser. Measure panel refresh separately on hardware.
- **Check the fit.** Try the same expression on a round, square, portrait, cutout or K151 screen. Display settings control the frame, status icons, caption and expression details.

![Connecting on the five bundled display profiles](docs/display-profiles.png)

## Use the engine

The native library includes a generated catalog. Build it with CMake 3.18 or newer and a C++17 compiler.

```sh
cmake -S . -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
build/native/aster-preview k151 pixel curious 540 build/curious.ppm
```

For an existing CMake project, link the `aster::expression` target or vendor just [engine/](engine) and include [sources.cmake](engine/sources.cmake). Each robot owns its controller and renderer. The host supplies a monotonic clock, a tile buffer and a write callback. The engine handles transitions, drawing and partial updates.

[Connect a display](docs/integration.md) · [Event priority and timing](docs/animation-engine.md) · [Display geometry](docs/display-adaptation.md) · [CPU benchmarks](tests/benchmarks/README.md)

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

Edit a [scene and its animation track](docs/expression-spec.md) under [assets](assets). For new scenes, update [gallery order](studio/src/gallery/order.json) and [translations](locales). Regenerate the catalog before rebuilding either target.

```sh
python tools/validate_assets.py
python tools/compile_assets.py
python -m unittest discover -s tests
cmake --build build/native
ctest --test-dir build/native --output-on-failure
python tools/compare_reference.py --quick
python tools/build_studio.py
node tests/integration/wasm.cjs
```

The final check compares the embedded WASM with the native preview. Run `python tools/generate_preview.py --gallery` to refresh the animated strip above.

[Architecture](docs/architecture.md) · [Visual regression](docs/visual-review.md) · [Roadmap](docs/extensions.md)

Hardware drivers, networking, pairing and emotion inference belong to the host application. The setup screens illustrate layout only.
