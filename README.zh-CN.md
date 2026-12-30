<h1 align="center"><a href="https://aster-online.github.io/aster-expression/k151-classic.mp4"><img src="docs/k151-hero.gif" width="100%" alt="Aster Expression · 点击观看 K151 用 Classic 皮肤醒来、眨眼"></a></h1>

<p align="center">
  <a href="https://github.com/aster-online/aster-expression/actions/workflows/studio.yml"><img src="https://github.com/aster-online/aster-expression/actions/workflows/studio.yml/badge.svg?branch=main" alt="主分支构建、测试与发布状态"></a>
  <a href="#许可"><img src="https://img.shields.io/badge/code-MIT-21866f" alt="代码采用 MIT 许可"></a>
  <a href="docs/integration.zh-CN.md"><img src="https://img.shields.io/badge/engine-C%2B%2B17-21759b" alt="C++17 引擎"></a>
  <a href="https://aster-online.github.io/aster-expression/"><img src="https://img.shields.io/badge/Studio-WASM-6757c9" alt="WebAssembly 在线体验"></a>
</p>

<p align="center">
  <strong>给小机器人一双会动的眼睛。</strong> 在浏览器里预览表情，再用同一套 C++ 引擎在 RGB565 屏幕上播放。
</p>

<p align="center">
  <a href="https://aster-online.github.io/aster-expression/"><strong>在线体验 ↗</strong></a> ·
  <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4">▶ Classic 3D 短片 · 16 秒配乐版</a> ·
  <a href="docs/integration.md">固件接入</a> ·
  <a href="README.md">English</a>
</p>

## 同一个动作，三种皮肤

[![Pixel、Classic 和 Amber 的好奇表情，点击观看同步动画](docs/skins-poster.png)](docs/skins.gif)

<p align="center">
  <a href="https://aster-online.github.io/aster-expression/#wall/pixel"><strong>Pixel</strong> ↗</a>&emsp;
  <a href="https://aster-online.github.io/aster-expression/#wall/classic"><strong>Classic</strong> ↗</a>&emsp;
  <a href="https://aster-online.github.io/aster-expression/#wall/amber"><strong>Amber</strong> ↗</a>
</p>

## 46 个场景，一面表情墙

[打开表情墙](https://aster-online.github.io/aster-expression/#wall/pixel)，暂停后切换皮肤，就能对比同一帧。点任意一格，可以放大看动作、拖动时间轴。墙上有 **43 个引擎动画**和 **3 个模拟配网页面**。

[![Pixel 像素风全场景动图，点击进入互动表情墙](docs/pixel-wall.gif)](https://aster-online.github.io/aster-expression/#wall/pixel)

<details>
<summary><strong>Classic</strong> · 展开 46 个场景的 GIF 表情墙</summary>

[![Classic 全场景动图](docs/classic-wall.gif)](https://aster-online.github.io/aster-expression/#wall/classic)

[打开 Classic 互动表情墙 ↗](https://aster-online.github.io/aster-expression/#wall/classic)

</details>

<details>
<summary><strong>Amber</strong> · 展开 46 个场景的 GIF 表情墙</summary>

[![Amber 全场景动图](docs/amber-wall.gif)](https://aster-online.github.io/aster-expression/#wall/amber)

[打开 Amber 互动表情墙 ↗](https://aster-online.github.io/aster-expression/#wall/amber)

</details>

## 在 Studio 里试试

Studio 通过 WebAssembly 运行渲染器，页面加载后就能离线使用。右下角可切换中文。

- **[摸摸头](https://aster-online.github.io/aster-expression/#cuddle/pixel)**　看右上角的爱心跳动。把 Pixel 的黑色间隙调到 1 像素，可以看清每个发光方块。
- **[模拟对话](docs/dialogue.gif)**　点「模拟对话」，用 7.4 秒看完从连接到说话、被打断的过程。按空格暂停，拖动时间轴逐帧看。
- **[切换屏幕](https://aster-online.github.io/aster-expression/#connecting/classic)**　对比同一个连接动画在[十种屏幕布局](docs/display-adaptation.zh-CN.md)中的效果。边框、标题、电量和信号都能单独开关。

![从 128 × 128 的 AtomS3R 到 412 × 412 的 Watcher，十种屏幕的连接动画](docs/display-profiles.png)

## 接入机器人

引擎最低要求 C++17，已有 C++20 项目可以沿用原设置。复制 [engine/](engine) 到固件项目中。下面的 CMake 示例假设目标名是 `robot`。

```cmake
include("${CMAKE_CURRENT_LIST_DIR}/engine/sources.cmake")
target_sources(robot PRIVATE ${ASTER_EXPRESSION_SOURCES})
target_include_directories(robot PRIVATE "${ASTER_EXPRESSION_INCLUDE_DIR}")
target_compile_features(robot PRIVATE cxx_std_17)
```

按照[接入示例](docs/integration.md)提供单调时钟、分块缓冲区和写屏回调。引擎负责表情过渡和局部刷新，宿主负责硬件驱动、联网和配对。

<details>
<summary>手边没有硬件？在电脑上渲染一帧</summary>

准备 CMake 3.18 或更高版本和 C++17 编译器，在仓库根目录运行以下命令。

```sh
cmake -S . -B build/native
cmake --build build/native
build/native/aster-preview k151 pixel curious 540 build/curious.ppm
```

`build/curious.ppm` 是 Pixel 好奇动画第 540 毫秒的画面。

</details>

## 许可

项目代码、表情定义和运行时资源采用 [MIT 许可证](LICENSE)。品牌标志和宣传素材（包括演示图片、视频及配乐）保留所有权利。

## 鸣谢

感谢 Dennis Hoelscher 的 [FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes) 项目。Aster 在参数化眼型、眨眼和视线移动上参考了其中的部分设计思路，布局与渲染代码由 Aster 独立实现。

---

[离线版 Studio](studio/README.md#build-studio-offline) · [制作表情](studio/README.md#make-an-expression) · [屏幕适配](docs/display-adaptation.md) · [渲染对比](studio/README.md#compare-eye-renderers) · [架构](docs/architecture.md)
