# Aster Expression

面向机器人小屏幕的 C++17 表情引擎。在浏览器里预览眨眼、侧目和闹钟提醒，再用同一套绘制代码输出到 RGB565 屏幕。

**[在线体验 Aster Studio ↗](https://aster-online.github.io/aster-expression/)** · [English](README.md) · [固件接入](docs/integration.md) · [Studio 使用指南](studio/README.md)

[![点击进入 Studio，试看像素风的好奇、摸头、闹钟和眨眼](docs/pixel-gallery.gif)](https://aster-online.github.io/aster-expression/)

[好奇](https://aster-online.github.io/aster-expression/#curious) · [摸头](https://aster-online.github.io/aster-expression/#cuddle) · [闹钟](https://aster-online.github.io/aster-expression/#alarm) · [得意](https://aster-online.github.io/aster-expression/#proud)

## 先试试这几个效果

Studio 通过 WebAssembly 运行 C++ 渲染器，包含 **43 个原生动画和 3 个配网页示意**。页面加载后即可离线运行。右下角可切换中文，预览标题另支持日语、韩语和西班牙语。

- **像素屏**　默认使用 Pixel 皮肤，K151 上是 8 × 8 实心方块。把黑色间隙调到 1 像素，就能看到点阵屏的颗粒感。
- **[模拟对话](docs/dialogue.gif)**　用 7.4 秒演示连接、聆听、思考、说话和被打断的过程。语音能量由程序模拟。按空格暂停，拖动时间轴逐帧查看。
- **[渲染对比](docs/native-frames.png)**　选择 Classic 或 Amber 后，可以拖动分隔线对比 Vector 和 SDF。跑分显示浏览器内的绘制耗时，硬件刷新率需要上板测量。
- **屏幕适配**　支持 K151、方屏、圆屏、竖屏和异形屏。可单独设置边框、信号、电池、标题和表情装饰。

![五种屏幕的连接布局](docs/display-profiles.png)

## 接入设备

仓库已包含生成的资源表。准备 CMake 3.18 及以上版本和 C++17 编译器后，在仓库根目录执行以下命令。

```sh
cmake -S . -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
build/native/aster-preview k151 pixel curious 540 build/curious.ppm
```

已有 CMake 项目可以链接 `aster::expression`，也可以单独引入 [engine/](engine)，通过 [sources.cmake](engine/sources.cmake) 获取核心源码和头文件目录。每台机器人独立管理表情状态，宿主提供单调时钟、分块缓冲区和写屏回调。

[接入示例](docs/integration.md) · [事件与调度](docs/animation-engine.md) · [屏幕适配](docs/display-adaptation.md) · [性能基准](tests/benchmarks/README.md)

## 构建离线版 Studio

准备 Python 3.13 和 [uv](https://docs.astral.sh/uv/)，在仓库根目录执行以下命令。

```sh
uv venv --python 3.13
source .venv/bin/activate
uv pip install -e '.[dev,studio]'
python tools/build_studio.py
```

直接打开 `build/studio/Aster-Studio.html`。引擎、资源和界面都在这一个文件里。

## 修改表情

修改 [assets](assets) 中的场景与动画轨道后，运行 `python tools/compile_assets.py` 重新生成资源表，再构建引擎和 Studio。新增场景还需更新[图鉴顺序](studio/src/gallery/order.json)与[翻译](locales)。

[资源规范](docs/expression-spec.md) · [测试步骤](README.md#make-an-expression) · [视觉回归](docs/visual-review.md) · [后续计划](docs/extensions.md)

屏幕驱动、联网、设备配对和情绪推理由宿主应用负责。配网页仅展示布局。
