# Aster Expression

Aster 机器人的表情设计、屏幕适配、动画引擎与语义分类共用这一份仓库。表情定义表达什么，屏幕配置决定画在哪里，设备掌握何时显示。

![五种屏幕上的连接中布局](docs/display-profiles.png)

[整体架构](docs/architecture.md) · [屏幕适配](docs/display-adaptation.md) · [表情规范](docs/expression-spec.md) · [动画引擎](docs/animation-engine.md) · [情绪模型](docs/emotion-model.md) · [接入与版本](docs/integration.md)

## 当前可以使用

- 45 个场景的设计稿、8 个固定分类标签、5 个屏幕配置、1 个连接中眼型轨道样例。见 [assets](assets) 和 [schema](schema)。
- [K151 离线动效图鉴](docs/prototypes/k151/Aster-Faces.html) 可下载后在浏览器打开，包含原版与第二版对比。[逐项审核](docs/prototypes/k151/review.md) 记录了通知留白和表情调整。
- [C++17 布局头文件](engine/include/aster/Layout.hpp)、Python 标签枚举、资源校验、评审包与静态布局图生成工具。

图鉴是已有 Canvas 评审快照。上图是五个配置的静态排版验证。完整 C++ 动画、Studio/WASM、固件接入、模型训练和服务端推理仍在规划中。

## 本地检查

从仓库根目录运行。Python 3.13 开发依赖仅供工具使用，C++ 部分需要 CMake 和 C++17 编译器。

```sh
uv venv --python 3.13
source .venv/bin/activate
uv pip install -e '.[dev]' cmake
python tools/validate_assets.py
python tools/compile_assets.py
python tools/generate_preview.py
python -m unittest discover -s tests
cmake -S . -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

评审包输出到 `build/catalog.json`。示意图输出到 `docs/display-profiles.png`，包含五个参考配置。加入新屏幕时先按[适配流程](docs/display-adaptation.md)验证配置，执行 `python tools/generate_preview.py --display round` 时把 round 换成新配置的 id。

## 仓库入口

| 目录 | 职责 |
|---|---|
| [schema](schema) · [assets](assets) | 跨语言契约、作画意图、时间轨和屏幕配置 |
| [engine](engine) | 可编入固件和 WASM 的 C++ 核心 |
| [studio](studio) | 浏览器编辑、预览与批量导出 |
| [emotion](emotion) · [training](training) | Python 推理接口、独立训练与评测 |
| [tools](tools) · [tests](tests) | 离线工具、回归和资源预算 |
| [docs](docs) | 设计决定与原型存档 |
