# Aster Expression

A C++17 animation engine and an offline gallery for robot eyes. Aster Studio compiles the same renderer to WebAssembly so you can review expressions before integrating a display.

[Studio](studio/README.md) · [Architecture](docs/architecture.md) · [Integration](docs/integration.md) · [Display profiles](docs/display-adaptation.md) · [Visual review](docs/visual-review.md) · [中文设计记录](README.zh-CN.md)

![K151 dialogue replay](docs/dialogue.gif)

The 7.4-second demo moves from connecting to listening, thinking and speaking, adds surprise and joy, then interrupts and returns to listening. The replay uses synthetic voice energy. The GIF includes host labels.

## Open Studio

Build the standalone file once with Python 3.13. The build installs a pinned Zig compiler in your virtual environment.

```sh
uv venv --python 3.13
source .venv/bin/activate
uv pip install -e '.[dev,studio]' cmake
python tools/build_studio.py
```

Open `build/studio/Aster-Studio.html` in a browser. You can move that one file anywhere and run it offline. English is the default. Choose Chinese in the footer.

- Browse 43 animations and three illustrative setup screens. Search names in English, Simplified Chinese, Japanese, Korean or Spanish.
- Switch between Classic and Amber on five panels. Scrub a single track or play the demo.
- Open **Display settings** to choose signal, battery, caption, expression details and a custom frame. Studio uses sample readings and the current scene title.
- Use **Eyes only** to hide all five layers. Reset restores the expression details.

![Five display profiles](docs/display-profiles.png)

## Build the native library

The generated catalog ships with the source. A C++17 compiler and CMake are sufficient for the native build.

```sh
cmake -S . -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

## Change an expression

Edit the [scenes and tracks](docs/expression-spec.md) in `assets/`, update the [Chinese translations](locales/zh-CN/scenes.json) and the Japanese, Korean and Spanish titles under `locales/`. Keep the [gallery order](studio/src/gallery/order.json) in sync. With the development environment active, run the following from the repository root. The last check uses Node.js.

```sh
python tools/validate_assets.py
python tools/compile_assets.py
python tools/compile_assets.py --check
python -m unittest discover -s tests
cmake --build build/native
ctest --test-dir build/native --output-on-failure
python tools/compare_reference.py --quick
python tools/build_studio.py
node tests/integration/wasm.cjs
```

For one still, run `python tools/generate_preview.py --display round --skin amber --scene happy --ms 260`. The result goes to `build/round.png`. Running without arguments replaces the documentation stills. Use `--dialogue` to regenerate the GIF.

![Native frames from both skins](docs/native-frames.png)

## Implementation status

The [controller](docs/animation-engine.md), layout, RGB565 renderer, optional display compositor and browser gallery run locally. See the [benchmark](tests/benchmarks/README.md) and [comparison with the original HTML](docs/visual-review.md) for test scope. Firmware integration, asset editing and a trained [emotion classifier](docs/emotion-model.md) remain on the [roadmap](docs/extensions.md).
