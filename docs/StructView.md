# StructView 绘图设计规范

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [StructView 与绘图工具](api/view-tools.html)

本文说明静态结构图的目标样式与验收标准。现有绘图器尚未实现全部样式。导出方法、JSON 字段和命令行参数见 [StructView API 参考](api/view-tools.html)。

**从左向右追踪一帧数据，沿竖线查它依赖的状态，在容器内找负责处理的组件。** 位置表达传输方向，边框色表达 Plugin 类别，线色和线型共同表达通信方式。图中不推断执行顺序、线程调度或实时流量。

## 1. 先排数据流，再挂总线

以 `full_app` 为例。下图用成员名简写，展示列与分支的位置。控制线、Process 和其余总线在示意中省略，完整图须保留。

```text
Application · 切换与分发（局部）

 [G1 RefereeState]     [↗ G1 RefereeState]
         ┆                       ┆
    referee_seed                 ┆
hik ─────────────────────→ camera_switch ──→ image_route ──→ aim_detector ──→ aim_tracker
                                                 ├────────→ buff_detector ─→ buff_tracker
                                                 └────────→ client

Application · 指令汇合（局部）

aim_tracker  ──→ cmd_route ──→ uart
                    ↑
buff_tracker ───────┘
```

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
- referee_seed 放在上方初始化区，竖接 RefereeState。uart 即使访问同一存储也留在最右列。两路全向检测各自竖接对应的 Omni 存储，在 aim_tracker 下方复用同号引用，避免跨图拉线。

## 2. Plugin 的六种固定样式

白底，正文统一用 `#172033`。强调色用于 2 px 边框和标题左侧色条，浅底只铺标题区。每个标题都显示类别和实例名，颜色随类别固定。同类多实例以短名和稳定 ID 区分，例如 `usb0`、`usb1`。没有成员名时用类型短名加节点 ID。

| Plugin | 强调色 | 浅底 | 轮廓与位置 |
|---|---|---|---|
| Application | `#334155` | `#F1F5F9` | 最外层直角框，标题下方留 GlobalMemory 区 |
| Device | `#00796B` | `#E0F5EF` | 双竖边卡片，按端口放在采集端或消费端 |
| Module | `#2454A6` | `#EAF1FF` | 圆角容器，左右边缘放 Port，内部放 Process 和局部存储 |
| Process | `#9D3568` | `#FCEAF3` | Module 内的窄卡片，按登记顺序排列，不补画调用箭头 |
| Router | `#7041A3` | `#F2EAFC` | 切角框，标题标明 Fanout 或 Selector，端口逐一展开 |
| Initial | `#945000` | `#FFF2D8` | 折角卡片，标注 init，仅占初始化区 |

每个 Plugin ID 只出现一次。无子节点的 Module 保留标题和端口，无连接的 Plugin 放在所属容器的独立区。能力按实际导出值用灰色文字列出。Highest、Wire、Trigger 不画成 Plugin。Memory 用中性灰底标签，Bus 用线表示，二者共用存储编号。

## 3. 连线字典

线宽与节距按 100% 显示的像素计。节距从实段开始，数字依次表示着色和留白长度。图例须画真实线样，长度至少 64 px，并配文字和端点。

| 关系 | 线色 | 线型 / 宽度 | 方向与端点 |
|---|---|---|---|
| 普通 Port | `#155BC0` | 实线 2 | 水平，实心三角指向接收端 |
| 可靠交付 Port | `#A13B24` | 双实线，各 1.5，中隙 2 | 水平，双线共用一个实心箭头 |
| 路由控制 Port | `#8A3DA5` | 点划线 8/3/2/3，宽 2 | 水平，空心三角指向控制入口 |
| GlobalBus | `#007368` | 长虚线 10/5，宽 2 | 竖直，存储端空心方块，客户端圆点 |
| LocalBus | `#975900` | 圆点线 2/4，宽 2 | 竖直，存储端空心圆，客户端圆点 |

- 箭头沿实际传输方向。交付方式不明确时用单实线，图例标注“Port，交付方式未细分”。可靠交付与控制同时成立时，用双线加“控制”标签。
- 每条 Wire 对应一对端口，标出 Topic。相同端点间的不同 Topic 各占一轨。图像、检测结果和指令靠 Topic 或载荷名区分。参数表沿用 GlobalBus 线型。初始化若明确可标 init，不另造一条数据流。
- Bus 只表示绑定，默认无箭头。读写方向已确认时才加 R、W 或 RW。无法识别的连接显示灰色问号，在图下注明原因。

## 4. 布局与避让

1. **定列。** 仅用 Port 关系排左右顺序。每个节点放在最远前驱的下一列，平行分支共享列。环路先收成一组，组内按主路径展开，回边走底部独立水平通道，保留真实箭头。相同条件按节点 ID 排序。
2. **定行。** 主链居中，分支上下展开，汇合点对齐分支中线。短支路在末端停下。端口从右出、从左入，跨行只在列间短距离竖折。交叉处留白断开，禁止用连接点表示交叉。
3. **定存储。** 同名 Topic 若载荷、作用域或宿主不同，必须分开显示。每份存储只有一个主标签，写编号、Topic 和载荷。Global 放在 Application 顶部，Local 放在宿主内部底部。不同宿主的同名 Local 独立编号。
4. **接竖线。** 主标签对齐首个客户端所在列，其他列用同号空心引用标签，例如 `↗ G1 RefereeState`。同列能避开节点时共用竖干，各接点用实心圆。否则分轨。跨容器只在边界预留口穿过，线落到实际登记的客户端，不能把 Process 的访问转记到 Module。缺少唯一匹配时标“待定位”。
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
