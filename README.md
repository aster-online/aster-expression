<h1 align="center"><a href="https://aster-online.github.io/aster-expression/k151-classic.mp4"><img src="docs/k151-hero.gif" width="100%" alt="Aster Expression · Watch the K151 robot wake up and wink in Classic"></a></h1>

<p align="center">
  <a href="https://github.com/aster-online/aster-expression/actions/workflows/studio.yml"><img src="https://github.com/aster-online/aster-expression/actions/workflows/studio.yml/badge.svg?branch=main" alt="Build, tests and deployment on main"></a>
  <a href="#license"><img src="https://img.shields.io/badge/code-MIT-21866f" alt="Code license MIT"></a>
  <a href="docs/integration.md"><img src="https://img.shields.io/badge/engine-C%2B%2B17-21759b" alt="C++17 engine"></a>
  <a href="https://aster-online.github.io/aster-expression/"><img src="https://img.shields.io/badge/Studio-WASM-6757c9" alt="WebAssembly Studio"></a>
</p>

<p align="center">
  <strong>Animated eyes for small robots.</strong> Preview them in your browser and run the same C++ renderer on an RGB565 display.
</p>

<p align="center">
  <a href="https://aster-online.github.io/aster-expression/"><strong>Open Studio ↗</strong></a> ·
  <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4">▶ Classic in 3D · 16s with music</a> ·
  <a href="docs/integration.md">Firmware</a> ·
  <a href="README.zh-CN.md">简体中文</a>
</p>

## Three skins, one motion

[![Pixel, Classic and Amber looking curious. Play the synchronized animation](docs/skins-poster.png)](docs/skins.gif)

<p align="center">
  <a href="https://aster-online.github.io/aster-expression/#wall/pixel"><strong>Pixel</strong> ↗</a>&emsp;
  <a href="https://aster-online.github.io/aster-expression/#wall/classic"><strong>Classic</strong> ↗</a>&emsp;
  <a href="https://aster-online.github.io/aster-expression/#wall/amber"><strong>Amber</strong> ↗</a>
</p>

## 46 scenes in motion

[Open the wall](https://aster-online.github.io/aster-expression/#wall/pixel) and pause it to compare skins at the same instant. Pick any tile to inspect its timeline. The wall includes **43 engine animations** and **3 simulated setup screens**.

[![Pixel wall with all 46 scenes, from a curious glance to a ringing alarm](docs/pixel-wall.gif)](https://aster-online.github.io/aster-expression/#wall/pixel)

<details>
<summary><strong>Classic</strong> · Show all 46 scenes as a GIF</summary>

[![Classic wall with all 46 scenes](docs/classic-wall.gif)](https://aster-online.github.io/aster-expression/#wall/classic)

[Explore the Classic wall ↗](https://aster-online.github.io/aster-expression/#wall/classic)

</details>

<details>
<summary><strong>Amber</strong> · Show all 46 scenes as a GIF</summary>

[![Amber wall with all 46 scenes](docs/amber-wall.gif)](https://aster-online.github.io/aster-expression/#wall/amber)

[Explore the Amber wall ↗](https://aster-online.github.io/aster-expression/#wall/amber)

</details>

## Try it in Studio

Studio runs the renderer through WebAssembly. After the page loads, it works offline.

- **[Pat the robot’s head](https://aster-online.github.io/aster-expression/#cuddle/pixel)** and watch the heart in the corner. Set **Black gap** to **1 px** to see individual Pixel cells.
- **[Watch a conversation](docs/dialogue.gif)** with **Play dialogue**. The 7.4-second simulation runs from connection to speech and interruption. Press Space to pause and scrub the timeline.
- **[Switch displays](https://aster-online.github.io/aster-expression/#connecting/classic)** to see how the connecting animation fits [ten display profiles](docs/display-adaptation.md). Toggle the frame, caption, battery and signal independently.

![Connecting on ten displays, from the 128 × 128 AtomS3R to the 412 × 412 Watcher](docs/display-profiles.png)

## Run it on a robot

The engine requires C++17 or newer. C++20 projects can keep their current standard. Copy [engine/](engine) into your firmware project. For a CMake target named `robot`, add these lines next to the copied directory.

```cmake
include("${CMAKE_CURRENT_LIST_DIR}/engine/sources.cmake")
target_sources(robot PRIVATE ${ASTER_EXPRESSION_SOURCES})
target_include_directories(robot PRIVATE "${ASTER_EXPRESSION_INCLUDE_DIR}")
target_compile_features(robot PRIVATE cxx_std_17)
```

Follow the [display example](docs/integration.md) to supply a monotonic clock, a tile buffer and a write callback. The engine handles transitions and partial redraws. Your application handles drivers, networking and pairing.

<details>
<summary>No hardware handy? Render a frame on your computer</summary>

From the repository root, use CMake 3.18 or newer and a C++17 compiler.

```sh
cmake -S . -B build/native
cmake --build build/native
build/native/aster-preview k151 pixel curious 540 build/curious.ppm
```

Open `build/curious.ppm` to see Pixel’s curious look at 540 ms.

</details>

## License

The [MIT License](LICENSE) covers the code, expression definitions and runtime assets. All rights are reserved for the brand marks and promotional media, including demo images, videos and music.

## Acknowledgments

Thanks to Dennis Hoelscher for [FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes). Its approach to eye shapes, blinking and gaze inspired parts of Aster’s design. Aster uses its own layout and rendering code.

---

[Build Studio offline](studio/README.md#build-studio-offline) · [Create an expression](studio/README.md#make-an-expression) · [Display layouts](docs/display-adaptation.md) · [Vector vs. SDF](studio/README.md#compare-eye-renderers) · [Architecture](docs/architecture.md)
