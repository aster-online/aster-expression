<h1 align="center">Aster Expression</h1>

<p align="center"><strong>English</strong> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.ja.md">日本語</a></p>

<p align="center"><strong>Give a small robot expressive eyes.</strong><br>Try a blink in your browser, then run the same C++ renderer on an RGB565 screen.</p>

<p align="center"><a href="https://aster-online.github.io/aster-expression/"><strong>Open Studio ↗</strong></a> · <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4">Watch the film</a> · <a href="docs/integration.md">Integration</a></p>

<p align="center">
  <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4"><picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/aster-expression.svg">
    <img src="docs/k151-hero.gif" width="100%" alt="K151 wakes up and winks in Classic. Open the 16-second film with sound.">
  </picture></a>
</p>

## Try one gesture in three skins

[Pat the robot’s head](https://aster-online.github.io/aster-expression/#cuddle/pixel) and watch the heart appear. Pause the animation, then switch skins to compare the eyes at the same instant. No installation or hardware required.

<p align="center">
  <a href="docs/skins.gif"><img src="docs/skins-poster.png" width="100%" alt="A curious look in Pixel, Classic and Amber. Open the synchronized animation."></a>
</p>

[Pixel](https://aster-online.github.io/aster-expression/#wall/pixel) · [Classic](https://aster-online.github.io/aster-expression/#wall/classic) · [Amber](https://aster-online.github.io/aster-expression/#wall/amber) · [Dialogue demo](docs/dialogue.gif)

The expression wall includes **43 animations and 3 setup previews**. Pick a tile to scrub the timeline, or choose **Play dialogue** to see a call from connection to interruption in 7.4 seconds.

<details>
<summary>View all three animated galleries</summary>

[![Pixel expression wall](docs/pixel-wall.gif)](https://aster-online.github.io/aster-expression/#wall/pixel)

[![Classic expression wall](docs/classic-wall.gif)](https://aster-online.github.io/aster-expression/#wall/classic)

[![Amber expression wall](docs/amber-wall.gif)](https://aster-online.github.io/aster-expression/#wall/amber)

</details>

## Fit the eyes to your screen

[Try the connecting animation](https://aster-online.github.io/aster-expression/#connecting/classic) on **10 display layouts**. The eyes scale together. Each layout reserves space for the indicator, caption and status icons. Check the circular mask and cutouts before choosing a board.

<p align="center">
  <a href="docs/display-profiles.png"><img src="docs/display-profiles.png" width="100%" alt="Ten displays from the 128 × 128 AtomS3R to the 412 × 412 Watcher."></a>
</p>

[Display profiles](docs/display-adaptation.md) · [Create an expression](studio/README.md#make-an-expression) · [Vector vs. SDF](studio/README.md#compare-eye-renderers)

## Embed the renderer

Copy [engine/](engine) into your project. The minimum standard is **C++17**. C++20 targets can keep their compiler settings. For a CMake target named `robot`, add the following lines.

```cmake
include("${CMAKE_CURRENT_LIST_DIR}/engine/sources.cmake")
target_sources(robot PRIVATE ${ASTER_EXPRESSION_SOURCES})
target_include_directories(robot PRIVATE "${ASTER_EXPRESSION_INCLUDE_DIR}")
target_compile_features(robot PRIVATE cxx_std_17)
```

Supply a monotonic clock, a tile buffer and a display callback as shown in the [integration guide](docs/integration.md). The engine handles transitions and redraws the regions that change.

<details>
<summary>Render a frame on your computer</summary>

Run from the repository root with CMake 3.18+ and a C++17 or newer compiler.

```sh
cmake -S . -B build/native
cmake --build build/native
build/native/aster-preview k151 pixel curious 540 build/curious.ppm
```

Open `build/curious.ppm` to see the frame at 540 ms.

</details>

[Build Studio offline](studio/README.md#build-studio-offline) · [Architecture](docs/architecture.md) · [Build status](https://github.com/aster-online/aster-expression/actions/workflows/studio.yml)

## License

The [MIT License](LICENSE) covers the code, expression definitions and runtime assets. All rights are reserved for the brand marks and promotional media, including demo images, videos and music.

Thanks to Dennis Hoelscher for [FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes). Its approach to eye shapes, blinks and gaze inspired Aster’s independently implemented layout and rendering code.
