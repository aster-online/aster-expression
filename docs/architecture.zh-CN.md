> 以下是早期 P0 设计记录。最新的 Studio 和显示图层接口请参阅[英文版](architecture.md)。

# 架构与边界

P0 已交付资源工具、C++ 核心和离线预览。设备和浏览器后续可共享同一套时序和几何。设备离线时，唤醒、连接、低电量和配网仍应独立工作。

```mermaid
flowchart TB
    Schema[契约与标签] --> Author[表情资产与屏幕配置]
    Author --> Pack[离线验证与编译]
    Pack --> Core[C++ 动画与布局]
    Core --> Native[固件内的原生库]
    Core --> Wasm[浏览器 WASM]
    Wasm --> Studio[Studio 编辑与模拟]
    Studio -->|导出草稿| Author
    Schema --> Train[多语言训练与评测]
    Train --> Model[独立模型包]
    Model --> SDK[Python 推理 SDK]
    SDK --> Server[Aster Server]
    Server -.会话级语义提示.-> Device[ESP32 设备适配层]
    Device -->|状态、提示、时钟| Native
    Native -->|局部像素与脏区| Device
    Device --> LCD[显示驱动]
```

箭头描述目标数据流。构建时从引擎和选中的资产生成固件或 WASM，运行时设备无需 Python、浏览器或模型。三个产物独立发版。

| 产物 | 输入与输出 | 边界 |
|---|---|---|
| `aster-expression-engine` | 本机事件、表情提示、单调时间、显示配置 → 眼型、装饰与局部像素 | C++17，核心无 ESP-IDF、LVGL、音频、网络及文件系统依赖 |
| `aster-expression-studio` | 可编辑资源 → 实时预览、时间轴与评审包 | 浏览器调用同一核心的 WASM 构建。界面负责选择、编辑和回放 |
| `aster-emotion` | 已完成短句、说话者和有限上下文 → 标签、置信度和有效期 | Python 库由 Server 加载。模型、分词器单独分发，无须单独常驻服务 |

## 仓库之间如何协作

- 本仓库维护眼睛的表达、动画、布局、安全区与标签。设计师改动 `assets/` 后跑校验。评审快照保留原样，用作视觉基线。
- `aster-esp32` 选择屏幕配置，负责电量、网络状态、字幕字体、二维码、旋转、总线及刷新调度。只有设备能决定是否进入通话、执行动作或显示系统页面。
- `aster-server` 管理设备身份与能力、对话和通知，决定是否投递短时提示。它无需知道屏幕形状或像素坐标。
- 参考 RoboEyes 一类项目的眨眼、视线和参数化眼型思路。当前独立编写布局代码，未引入其源码或依赖。

## 当前实现的数据流

```mermaid
flowchart LR
    Brief[45 项场景稿] --> Compiler[验证与编译]
    Tracks[动画轨道] --> Compiler
    Profiles[皮肤与显示配置] --> Compiler
    Compiler --> Tables[静态常量表]
    Tables --> Engine[ExpressionEngine]
    Host[宿主本地状态与事件] --> Engine
    Engine --> Sample[时间轴与混合]
    Sample --> Layout[动态边界与视线]
    Controls[能量与眨眼] --> Layout
    Layout --> Renderer[RGB565 分块绘制]
    Budget[能力配置与耗时反馈] --> Renderer
    Renderer --> Output[同步写入回调]
```

所有资源经过离线检查。只读表可由多台设备或多个预览实例共享，每张脸的时间、覆盖和上一帧独立。一次状态更新只修改当前实例。外部调用者负责事件来源和授权。

| 阶段 | 范围 | 验收 |
|---|---|---|
| P0 本次 | 参数化眼型、皮肤、计算运动范围、时间轴、混合与抢占、渲染预算 | 五屏双皮肤、抢占与超时、局部刷新等价、缓冲上限和失败恢复 |
| P1 | 性格、注视仲裁、动作标记、多语言、Studio/WASM 和 K151 适配 | 视觉复审、浏览器与原生一致、实机音频并发与降级 |
| P2 | 心境、分屏与更多后端、资源包、可选语义分类接入 | 配置兼容、安装回退、模型评测与会话隔离 |
| P3 | 用户制作与个性化 | 内容授权和版本治理 |

[后续扩展](extensions.zh-CN.md)列出每项能力的接入位置。首版不依赖模型、在线服务或摄像头。
