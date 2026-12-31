<h1 align="center">Aster Expression</h1>

<p align="center"><a href="README.md">English</a> · <strong>简体中文</strong> · <a href="README.ja.md">日本語</a></p>

<p align="center"><strong>给小机器人一双会动的眼睛。</strong><br>先在浏览器里试试眨眼，再用同一套 C++ 渲染器画到 RGB565 屏幕上。</p>

<p align="center"><a href="https://aster-online.github.io/aster-expression/"><strong>打开 Studio ↗</strong></a> · <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4">观看短片</a> · <a href="docs/integration.md">固件接入</a></p>

<p align="center">
  <a href="https://aster-online.github.io/aster-expression/k151-classic.mp4"><picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/aster-expression.svg">
    <img src="docs/k151-hero.gif" width="100%" alt="K151 用 Classic 皮肤醒来、眨眼。点击观看 16 秒配乐短片。">
  </picture></a>
</p>

## 一个动作，三种皮肤

[摸摸它的头](https://aster-online.github.io/aster-expression/#cuddle/pixel)，看看右上角跳动的爱心。暂停后切换皮肤，就能对比同一帧里的眼神。不用安装软件或连接硬件。

<p align="center">
  <a href="docs/skins.gif"><img src="docs/skins-poster.png" width="100%" alt="三种皮肤下的好奇表情，点击查看同步动画。"></a>
</p>

[Pixel](https://aster-online.github.io/aster-expression/#wall/pixel) · [Classic](https://aster-online.github.io/aster-expression/#wall/classic) · [Amber](https://aster-online.github.io/aster-expression/#wall/amber) · [模拟对话](docs/dialogue.gif)

表情墙有 **43 个动画和 3 个配网预览**。点开任意一格就能拖动时间轴。选择「模拟对话」，用 7.4 秒看完从连接到被打断的过程。

<details>
<summary>展开三套动态表情墙</summary>

[![Pixel 表情墙](docs/pixel-wall.gif)](https://aster-online.github.io/aster-expression/#wall/pixel)

[![Classic 表情墙](docs/classic-wall.gif)](https://aster-online.github.io/aster-expression/#wall/classic)

[![Amber 表情墙](docs/amber-wall.gif)](https://aster-online.github.io/aster-expression/#wall/amber)

</details>

## 让眼睛适应屏幕

用[连接动画](https://aster-online.github.io/aster-expression/#connecting/classic)对比 **10 种屏幕布局**。双眼等比缩放，角标、标题和状态栏各有独立区域。选板前可以检查圆屏边缘和异形屏缺口处的效果。

<p align="center">
  <a href="docs/display-profiles.png"><img src="docs/display-profiles.png" width="100%" alt="从 128 × 128 的 AtomS3R 到 412 × 412 的 Watcher，十种屏幕布局。"></a>
</p>

[屏幕布局](docs/display-adaptation.zh-CN.md) · [制作表情](studio/README.md#make-an-expression) · [渲染对比](studio/README.md#compare-eye-renderers)

## 接入固件

把 [engine/](engine) 复制到固件项目中。最低要求 **C++17**，C++20 项目可以沿用自己的编译设置。以下示例假设 CMake 目标名为 `robot`。

```cmake
include("${CMAKE_CURRENT_LIST_DIR}/engine/sources.cmake")
target_sources(robot PRIVATE ${ASTER_EXPRESSION_SOURCES})
target_include_directories(robot PRIVATE "${ASTER_EXPRESSION_INCLUDE_DIR}")
target_compile_features(robot PRIVATE cxx_std_17)
```

按[接入指南](docs/integration.md)提供单调时钟、分块缓冲区和写屏回调。引擎处理表情过渡，只刷新发生变化的区域。

<details>
<summary>用电脑渲染一帧</summary>

在仓库根目录运行，需要 CMake 3.18 及以上版本和支持 C++17 或更新标准的编译器。

```sh
cmake -S . -B build/native
cmake --build build/native
build/native/aster-preview k151 pixel curious 540 build/curious.ppm
```

打开 `build/curious.ppm` 查看第 540 毫秒的画面。

</details>

[离线构建 Studio](studio/README.md#build-studio-offline) · [架构](docs/architecture.md) · [构建状态](https://github.com/aster-online/aster-expression/actions/workflows/studio.yml)

## 许可

代码、表情定义和运行时资源采用 [MIT 许可证](LICENSE)。品牌标志和宣传素材（包括演示图片、视频及配乐）保留所有权利。

感谢 Dennis Hoelscher 的 [FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes)。它的眼型、眨眼和视线设计为 Aster 提供了灵感，布局和渲染代码由 Aster 独立实现。
