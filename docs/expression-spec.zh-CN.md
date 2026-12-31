> 以下是早期 P0 设计记录。最新的 Studio 和显示图层接口请参阅[英文版](expression-spec.md)。

# 场景 v1 与动画 v2

[图鉴与原始设计说明](prototypes/k151/README.md) 记录 45 项设计和审美取舍。版本化资产以 `assets/<group>/<id>.json` 为准，原型目录只作历史对照。抽取到自动化工具的标签顺序以 [labels.json](../schema/labels.json) 为准。

| 组 | 数量 | 谁触发 | 范围 |
|---|---:|---|---|
| emotions | 8 | 可选语义分类或明确选择 | 自然、开心、关心、惊讶、好奇、害羞、得意、委屈 |
| states | 12 | 本机通话与系统状态 | 待机、连接、听、想、说、打断、结束、播报、静音、离线、通话错误、音频错误 |
| reactions | 9 | 传感器及电源事件 | 招呼、触摸、抬起、晃动、睡眠、低电量、充电等 |
| motions | 4 | 已确认的动作事件 | 点头、摇头、环视、跳舞时配合显示 |
| notifications | 9 | 明确的通知类型 | 任务、构建、服务、会议、专注、休息、简报和消息 |
| setup | 3 | 设备配网流程 | 等待、扫码和结果页面 |

## 设计稿与轨道

- [场景规范](../schema/expression.schema.json) 中 `trigger` 描述进入条件，`visual` 描述视觉，`limit` 描述退出或禁用条件。这三个字段由人评审，不能直接解释执行。
- `duration_ms` 是建议持续时间。0 由状态或动作结束事件决定。自然标签 0 表示立即撤销语义覆盖。分类组之外的场景必须满足 `class_id=null` 和 `requires_classifier=false`。

## 动画 v2

每份场景有一份同名[时间轨](../assets/animations)。动画 JSON 在构建时根据[契约](../schema/animation.schema.json)校验。包含 id、repeat、decoration、可选 color、默认 pose 和关键帧。旧版实验轨道已迁移。[连接中](../assets/animations/connecting.json)用左右不同眼高和角标展示持续状态。[开心](../assets/animations/happy.json)演示弯眼和两次上扬。

| 属性 | 含义 |
|---|---|
| width、height | 乘以皮肤基础尺寸，闭眼用小眼高 |
| radius | 短边一半的比例，缺省继承皮肤 |
| rotation | 屏幕坐标系的顺时针角度，范围 ±35° |
| upper_lid、lower_lid | 从对应边缘向内裁去的眼高比例 |
| curvature | 正值形成笑弧，负值反向弯曲 |
| scale_x、scale_y | 在姿态宽高之上叠加挤压与拉伸 |
| opacity、tint | 相对纯色背景的透明混合和皮肤强调色权重 |
| x、y、spacing | 双眼剩余移动范围内的偏移比例与眼距倍率 |
| color、decoration | 整条轨道的可选 RGB 覆盖与矢量装饰 |
| shift、rise | 设计像素下的水平偏移、每只眼独立的垂直偏移，向右下为正 |
| close、cut | 眼睑闭合程度、上眼睑曲线的切入深度 |
| step_ms | 可选，1–1000 ms。只对姿态采样分步，省略时连续插值。角标和事件截止时间按原始时钟计算 |
| breathing、blink | 是否叠加呼吸和周期眨眼，二者独立于姿态步长 |

单眼合并顺序从低到高为皮肤和中性默认值、pose.both、pose.left/right、当前帧 both、当前帧 left/right。每帧分别解析，省略字段不会继承上个关键帧。at_ms 从 0 严格递增，2 到 64 帧，最后一帧不超过 60 秒。使用目标帧的 linear 或默认 smoothstep。循环首尾覆盖字段必须一致。非循环轨道结束保持末帧，事件寿命独立计算。

[皮肤](../assets/skins)独立定义眼宽、高、间距、圆角和调色板。[硬件能力](../assets/capabilities)约束资源使用。编译时合并为只读表，设备运行期按需选择。3 个配网轨道预留设计数据，P0 实际将显示权交给设备。

## 视觉评审底线

双眼是主体，不加嘴。思考点放右眼上方，连接时保留疑惑眼与独立转圈。说话只对当前表情做轻微调制。通知不得遮盖上下文字。扫码结果页可以完全退出绘眼。每项需要看静态辨识、进入与退出、时间连贯、语境贴切和误触发后果。
