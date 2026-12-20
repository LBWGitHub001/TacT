# StructView 绘图设计规范

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [StructView 与绘图工具](api/view-tools.html)

本文说明静态结构图的目标样式与验收标准。现有绘图器尚未实现全部样式。导出方法、JSON 字段和命令行参数见 [StructView API 参考](api/view-tools.html)。

**从左向右追踪一帧数据，按总线编号查它依赖的状态，在容器内找负责处理的组件。** 位置表达传输方向，边框色表达 Plugin 类别，线色和线型共同表达通信方式。图中不推断执行顺序、线程调度或实时流量。

## 1. 应用分层与横向总线

默认横向视图从上到下分为四行。只显示应用中实际存在的组件，空的初始化行或总线行自动省略。

1. **App** 显示应用名，外框包围整个应用。
2. **Initial 与 Parameter** 并排显示，标明各自访问的共享量。已写入的槽位标注 `WRITE`，橙色实线箭头指向对应的 GlobalBus 格子。Parameter 在运行期仍可更新参数。
3. **GlobalBus** 按 `| A | B | C | D |` 分格横排。每格显示图内编号、Topic 和载荷类型。
4. **Plugin 与数据流** 沿 Port 从左到右排布。模块的接口使用白底，LocalBus 在所属模块内部横排。绿色编号对应上方的全局总线。Process 的全局访问合并到所属 Module，保留原始 JSON 中的访问者信息。

![同时含 Initial 和 Parameter 的组合示意](components/Layout.svg)

上图是说明四行布局的组合示意，取材于 `param_app` 和 `full_app`。下表展示 `full_app` 的主链与分支。

表中列号表示横向位置，列名概括主链的处理阶段。两路全向检测在第 2 列即可开始。每条分支使用独立的 Router 端口。

| 泳道 | 1 采集 | 2 切换 | 3 分发 | 4 检测或消费 | 5 跟踪 | 6 选择 | 7 输出 |
|---|---|---|---|---|---|---|---|
| 自瞄 | hik | camera_switch | image_route | aim_detector | aim_tracker | cmd_route | uart |
| 能量机关 | | | 同上 | buff_detector | buff_tracker | 同上 | |
| 客户端 | | | 同上 | client | | | |
| 全向 0 | usb0 | omni_det0 | | | | | |
| 全向 1 | usb1 | omni_det1 | | | | | |

- “同上”共用一个 Router。分发端按目的泳道从上到下排出口，选择端按来源顺序排入口。`PreviewImage` 在 client 终止，不能续接选择器。
- `ImageRouteMask` 从 camera_switch 到 image_route，与 `RoutableImage` 平行分轨。`CommandSelection` 从 camera_switch 沿主链上方直达 cmd_route。不得穿过检测框。
- referee_seed 在初始化区引用 RefereeState。uart 即使访问同一存储也留在最右列。全向检测与跟踪通过对应的 G 编号关联。

## 2. Plugin 层级与专用角色

Parameter 直接显示角色名。Server 同时显示角色和业务类名，例如 Server · EchoServer。分发与选择分别显示 DataFanout 和 DataSelector。模块内部的同步过程统一显示为 Process，并保留具体类型名。图底部只列出当前图使用的组件样式，最外层 Application 单独标注。

![组件总览](components/Overview.svg)

[可编辑的多页 draw.io 文件](components/Components.drawio)

每个组件均提供同名 SVG 和 DOT 文件。九张组件图均取自示例应用，04 为 DataSelector。独立图省略父子组件和跨组件接线。

| 类型 | 强调色 | 浅底 | 识别方式 |
|---|---|---|---|
| Application | `#193956` | `#F1F5FA` | 最外层容器，包含各组件与共享存储 |
| Module | `#265EAD` | `#E4EEFF` | 普通计算模块，蓝色圆角容器 |
| Parameter | `#8B460B` | `#FFE7C7` | 参数模块，橙色容器与标签页形接口 |
| Server | `#A52648` | `#FFE7EF` | 请求应答模块，玫红色容器与组件形接口 |
| DataFanout | `#6444A1` | `#F2ECFF` | 分发路由器，标题标明 DataFanout |
| DataSelector | `#4338A1` | `#E1E7FF` | 选择路由器，靛色切角框 |
| Device | `#086959` | `#DCF5EE` | 设备，绿色卡片 |
| Initial | `#875514` | `#FFF3D6` | 初始化组件，浅黄色卡片 |
| Process | `#3667A4` | `#FFFFFF` | 模块内部的同步过程 |

每个 Plugin ID 只出现一次。无子节点的 Module 保留标题和端口，无连接的 Plugin 放在所属容器的独立区。能力按实际导出值用灰色文字列出。Highest、Wire、Trigger 不画成 Plugin。LocalBus 只显示实际创建的槽位，隐藏通用的局部存储和访问能力标签。

## 3. 连线字典

线宽与节距按 100% 显示的像素计。节距从实段开始，数字依次表示着色和留白长度。图例须画真实线样，长度至少 64 px，并配文字和端点。

| 关系 | 线色 | 线型 / 宽度 | 方向与端点 |
|---|---|---|---|
| 普通 Port | `#155BC0` | 实线 2 | 水平，实心三角指向接收端 |
| 可靠交付 Port | `#A13B24` | 双实线，各 1.5，中隙 2 | 水平，双线共用一个实心箭头 |
| 路由控制 Port | `#8A3DA5` | 点划线 8/3/2/3，宽 2 | 水平，空心三角指向控制入口 |
| GlobalBus | `#007368` | 横向分格 | 绿色虚线从槽位接至 Module 外框，同一模块对同一槽位只接一次 |
| 初始化写入 | `#B45309` | 实线箭头 | Initial 或 Parameter 指向写入的 GlobalBus 槽位 |
| LocalBus | `#758CA6` | 浅色分格 | 仅在所属 Module 内列出 Topic 与载荷类型，不画接线 |

- 箭头沿实际传输方向。交付方式不明确时用单实线，图例标注“Port，交付方式未细分”。可靠交付与控制同时成立时，用双线加“控制”标签。
- 每条 Wire 对应一对端口，标出 Topic。相同端点间的不同 Topic 各占一轨。图像、检测结果和指令靠 Topic 或载荷名区分。
- `Initial::init_memory` 和 Parameter 成功写入后，节点的 `buses` 项带有 `writes: true`。旧数据或普通绑定缺少这一标记时，不推断写入方向。无法识别的连接显示灰色问号，在图下注明原因。

## 4. 布局与避让

1. **定列。** 仅用 Port 关系排左右顺序。每个节点放在最远前驱的下一列，平行分支共享列。环路先收成一组，组内按主路径展开，回边走底部独立水平通道，保留真实箭头。相同条件按节点 ID 排序。
2. **定行。** 主链居中，分支上下展开，汇合点对齐分支中线。短支路在末端停下。端口从右出、从左入，跨行只在列间短距离竖折。交叉处留白断开，禁止用连接点表示交叉。
3. **定存储。** 同名 Topic 若载荷、作用域或宿主不同，必须分开显示。每份存储只有一个主标签，写编号、Topic 和载荷。Global 放在 Application 顶部，Local 放在宿主内部底部。不同宿主的同名 Local 独立编号。
4. **核对编号。** 模块中使用 G1、G2 等编号对应本图的全局槽位。访问一至两项时同时标出 Topic，更多时横排编号。跨图比对请使用 Topic 与载荷类型。LocalBus 不标注具体访问者。
5. **消除遮挡。** 先交换同列分支顺序，再分配独立线轨，最后扩大列距或画布。总线不参与定列。不得为了竖直对齐而把共享存储的上下游堆在同一列。

采用 8 px 网格。画布边距 32，容器内边距 16，节点最小宽度 160，列间净距至少 96，泳道净距至少 48，平行线中心距至少 12。标题 16 px，正文 14 px，线标至少 12 px。Topic 放在线段中部的白底标签内，与折点、箭头至少相隔 8 px。长模板名按参数换行，短名冲突时恢复必要的命名空间。空间不足时扩大画布，保留字号。图例置于底部，分列展示组件和连线。

## 5. 出图验收

| 样例 | 检查方法 |
|---|---|
| full_app | 对照装配树逐个核对六类 Plugin；沿自瞄和能量机关两路均能追到 uart；两条控制线可独立追踪；两个 USB 实例不合并。 |
| fanout_app | 逐条数 Tracker 的三路输出，确认三条独立 Wire；ImageHistory 与 TrackerState 的线型、作用域不同。 |
| min_app | DetectionState 保留在检测模块内，GimbalPose 位于全局区；Process 没有虚构 Port。 |
| 同名存储与共享客户端 | 同 Topic 的 Pose 和 Velocity 各接对应存储；两个串联 Module 访问同一存储后仍左右排列。 |
| 导出与灰度 | 对照输入逐项核对 Plugin ID、Port 边和存储客户端集合。100% 下无线穿字、无标签裁切；去色后仍能靠标题、轮廓、线型和端点识别关系。 |

组件归属见 [层级说明](Layers.md)，通信约束见 [数据流机制](Dataflow.md)。
