> 以下是早期 P0 设计记录。最新的 Studio 和显示图层接口请参阅[英文版](README.md)。

# Aster Expression

机器人表情使用同一套语义、动作时间轨和 C++17 绘制代码。屏幕布局、皮肤和硬件能力可分别选择。

[查看 HTML 第二版、首次移植和修订版逐帧对照](docs/visual-comparison.png) · [视觉回归方法](docs/visual-review.zh-CN.md)

![原生对话回放](docs/dialogue.gif)

这段 7.4 秒的 K151 离线回放依次展示连接、聆听、思考、说话时的惊讶与开心、打断和恢复聆听。声音能量由程序模拟，状态栏和标题由预览工具绘制。

[架构](docs/architecture.zh-CN.md) · [动画与事件](docs/animation-engine.zh-CN.md) · [屏幕适配](docs/display-adaptation.zh-CN.md) · [资源规范](docs/expression-spec.zh-CN.md) · [接入示例](docs/integration.zh-CN.md) · [性能基准](tests/benchmarks/README.md) · [后续扩展](docs/extensions.zh-CN.md) · [情绪分类](docs/emotion-model.zh-CN.md)

## P0 已实现

- 45 项设计稿与同名时间轨，8 个分类标签，2 套皮肤，5 个显示布局，2 个硬件能力配置。3 个配网场景让出页面。其余 42 项可由原生引擎绘制。
- C++17 时间轴、混合、抢占、动态边界、RGB565 分块输出、帧率和缓冲预算。运行时无需 Python 和 JSON 解析器。
- Python 资源校验、C++ 常量表生成、原生预览工具、几何与像素回归测试。保留 [K151 历史图鉴](docs/prototypes/k151/Aster-Faces.html) 和[原版审核](docs/prototypes/k151/review.md)。

![两套皮肤在同一时间点的原生输出](docs/native-frames.png)

![五种屏幕的连接布局](docs/display-profiles.png)

首版图标和时间轨用于验证引擎，仍要逐项打磨。自动眨眼、独立装饰动画、Studio/WASM、真实设备集成与模型推理见[扩展计划](docs/extensions.zh-CN.md)。

## 构建和检查

已有 CMake 和 C++17 编译器时，可直接从仓库根目录构建。资源表已提交到源码树。

```sh
cmake -S . -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

Python 3.13 开发环境供资源和预览工具使用。修改资产后按以下顺序执行。

```sh
uv venv --python 3.13
source .venv/bin/activate
uv pip install -e '.[dev]' cmake
python tools/validate_assets.py
python tools/compile_assets.py
python tools/compile_assets.py --check
python -m unittest discover -s tests
cmake -S . -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
python tools/compare_reference.py --quick
python tools/generate_preview.py
python tools/generate_preview.py --display round --skin amber --scene happy --ms 260
python tools/generate_preview.py --dialogue
```

单屏预览输出到 `build/round.png`。无参数更新文档中的两张图，`--dialogue` 更新动图。生成命令会覆盖同名文件。

## 目录

| 路径 | 用途 |
|---|---|
| [schema](schema) 与 [assets](assets) | 设计稿、轨道、皮肤、布局、设备能力和契约 |
| [engine/include/aster](engine/include/aster) | 公开 API 和编译后的常量表 |
| [engine/src](engine/src) | 时间轴、控制器、布局、渲染和行为扩展 |
| [tools](tools) 与 [tests](tests) | 编译、预览、单元测试与回归 |
| [studio](studio) | 后续浏览器编辑器 |
| [emotion](emotion) 与 [training](training) | 分类标签与训练计划 |
| [docs](docs) | 架构、契约与历史原型 |
