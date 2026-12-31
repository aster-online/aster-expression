> 以下是早期 P0 设计记录。最新的 Studio 和显示图层接口请参阅[英文版](visual-review.md)。

# K151 视觉回归

第四版使用[试稿图集](../tests/reference/take4/frames.png)和[时间索引](../tests/reference/take4/frames.json)。运行 `python tools/compare_reference.py` 可离线对比 43 个表情的 309 帧，加 `--quick` 可检查 20 个关键姿态。每帧的前景交并比至少为 99%。

## 旧版移植记录

![同一场景的三版轮廓](visual-comparison.png)

三列分别为原始 HTML 第二版、首次 C++ 移植和修订版。各行采样时刻依次为开心 260 ms、害羞 390 ms、委屈 620 ms、思考 390 ms、连接 260 ms、得意 390 ms、好奇 620 ms、惊讶 180 ms。图片按原始像素截取 y ∈ [32,198)，不含宿主 UI。

## 对照范围

在本机 Chrome 离线打开[原稿](prototypes/k151/Aster-Faces.html)，调用第二版 draw 函数。C++ 通过事件控制器、时间轨、布局和 RGB565 渲染器生成同一时刻的输出。两侧均为 320 × 240，Classic 皮肤，黑色背景，禁用上下状态文字。按 42 个可绘制场景的有效时长选取 301 帧。配网三个页面由宿主接管，未计入。

每帧转为亮度图，取亮度至少 95 的像素作为前景。对两张前景掩码求交集面积除以并集面积，最后对帧求算术平均。首次 C++ 移植为 64.90%，修订版为 97.85%。最小值约 74.71%，出现在 survey 的 3780 ms 闭眼帧。几像素高的眼睑对抗锯齿差异敏感。此数值不评价色彩、表情是否贴切、连续过渡、字幕、其他皮肤或实屏效果。

## 复现

按[构建说明](../README.zh-CN.md)生成 build/native/aster-preview。快速模式使用仓库中的 20 张原稿参考帧，无需浏览器。完整模式需要本地可解析的 playwright-core 和 Chromium 浏览器，CHROME_BIN 指向其可执行文件。

```sh
python tools/compare_reference.py --canvas-v2 --quick
node tools/capture_reference.cjs
python tools/compare_reference.py --canvas-v2
```

完整模式将逐帧分数写入 build/reference/scores.json。此次采用的回归下限为 301 帧平均 96.5%，单帧 70%。快速模式对闭眼帧要求至少 70%，其余 19 帧至少 93%。这些阈值用于发现明显倒退，细小装饰仍需目视复核。额外指定 --before 和旧版程序路径可输出三列图。首次移植只在本地保留了临时二进制，三列图作为本次评审记录。

## 实机差异

原稿中泪滴和腮红跟随眼睛，星光、思考点、转圈和小图标独立运动。参考画布允许绘制 166 行。原固件只有 156 行，接入时使用[兼容布局](integration.zh-CN.md)，上方部分装饰稍向下平移。已离线验证该布局不越界，尚未做真机验证。
