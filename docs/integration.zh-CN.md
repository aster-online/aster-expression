> 以下是早期 P0 设计记录。最新的 Studio 和显示图层接口请参阅[英文版](integration.md)。

# 宿主接入

核心是无平台依赖的静态库，最低要求 C++17。C++20 项目可以直接沿用自己的编译设置，持续集成覆盖两个标准。将本仓库作为 CMake 子目录引入并链接 `aster::expression`。编译资源随源码分发。当前没有修改固件、Server 或 WSS 协议。

## 原生最小示例

```cpp
#include <aster/ExpressionEngine.hpp>
#include <aster/generated/Catalog.hpp>

using namespace aster;
using namespace aster::assets;

ExpressionEngine face(skin_classic, display_k151, track_idle, track_listening);
Renderer renderer(display_k151, caps_k151);
uint16_t scratch[3200];

bool start(uint64_t now) {
    return face.submit({track_connecting, 1, 1, now}, now);
}

// copyTile must consume or copy pixels before it returns.
Result tick(uint64_t now, void* context,
            bool (*copyTile)(void*, Rect, const uint16_t*)) {
    Surface output{context, copyTile, scratch, 3200};
    return renderer.draw(face.frame(now), output, now);
}
```

完整可执行示例见 [preview.cpp](../tools/preview.cpp)。示例从常量表选择轨道，`dialogue` 分支按固定事件序列回放。生产宿主应遵守[事件与预算规则](animation-engine.zh-CN.md)，上报渲染耗时。受信输入为工具生成的静态轨道和已校验的布局。不得直接把外部数据解释为 C++ 对象。Engine 与 Renderer 必须使用同一布局。

## ESP32

- 使用现有 LVGL 所属任务运行控制器，从音频任务只接收播放能量快照。标签、传感器和授权动作由设备转换为有序事件。语音优先，繁忙时切换 Degraded。
- 坐标相对屏幕左上角。默认 K151 参考绘制区覆盖 y=32..197。接入原固件时复制 display_k151 并设置 layout.artwork = {0,41,320,156}，写入前将目标 y 减 41，向 LVGL 报告脏区时恢复全局坐标并转换右下边界。这会将顶部装饰略向下平移。若要保留原稿位置，先把画布扩到 166 行，偏移改为 32。同步回调不能把 scratch 指针留给尚未完成的 DMA。
- 宿主进入配网先接管画面。将 hidden 帧交给 Renderer 或调用 invalidate，返回后触发完整重绘。动作开始时提交对应轨道，动作结束调用 cancel，故障和打断立即提交新状态。真实电机控制继续留在固件。
- 上板前保留原绘制路径。检查 RAM、刷新延迟、画布残影、实屏色序、长标题、音频缺口和打断延迟。

## Studio 与 Server

Studio 后续编译同一核心为 WASM，对比相同事件和采样时刻的原生输出。现有历史图鉴只用于视觉评审。

Server 后续可选接入 Python 分类器。只向已声明兼容能力的设备下发授权语义 id、强度、剩余寿命、会话与话轮标识。宿主先按机器人和会话检查，再映射为本地 Emotion 事件。禁止远端指定基础状态、epoch、动作或渲染坐标。旧设备继续原协议。模型与策略状态按[模型设计](emotion-model.zh-CN.md)管理。

## 版本

动画契约与评审包此次升为 v2。已将唯一的 v1 实验轨道 connecting 迁移，构建器只接受 v2 轨道。场景稿、八类标签和显示契约仍为 v1。引擎、Studio、Python SDK 与模型分别发版。固件应固定资源与引擎的同一提交。
