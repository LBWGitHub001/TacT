# 数据流机制

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [端口与可靠交付](api/ports.html)

一帧图像要送到下游，使用 Port。检测要查询拍摄时刻的云台姿态，使用 GlobalBus。跟踪器只需要记住上一拍的内部状态，使用 LocalBus。

## 总图

实线是直连（Port，实现是 Wire），边上的名字是 Port 的 Topic。虚线是 GlobalBus，与 GlobalMemory 同一对象。一条实线只进一个下游，不在图上分叉。

```mermaid
flowchart TB
  GM["GlobalMemory GimbalPose"]
  subgraph cam [CameraModule]
    CamRun[run]
  end
  subgraph rec [RecorderModule]
    RecRun[run]
  end
  subgraph det [DetectorModule]
    DetRun[run]
    DetProc[Process]
    DetBus["GlobalBus GimbalPose"]
    LM["LocalMemory DetectionState"]
    DetRun --> DetProc
    DetProc --> DetBus
    DetBus --- GM
    LM -.->|"CreateLocalBus"| DetProc
    DetProc -.-> LM
  end
  subgraph aim [AimModule]
    AimRun[run]
    AimProc[Process]
    AimBus["GlobalBus GimbalPose"]
    AimRun --> AimProc
    AimProc --> AimBus
    AimBus --- GM
  end
  CamRun -->|"RawImage"| DetRun
  CamRun -->|"RecordImage"| RecRun
  DetRun -->|"ArmorObservations"| AimRun
```

- 实线：相同 Topic 的发送端（`OutPort` / `StrictOutPort`）与接收端（`InPort`）配成 Wire（单播）。`InPort` / `RequestPort` 必须有发送端（`TACT-E1001`）；`StrictOutPort` / `ResponsePort` 必须有接收端（`TACT-E1002`）；默认流式 `OutPort` 允许无接收端（启动报 `TACT-W1011`），生产者可用 `has_subscriber<"Topic">()` 跳过无订阅计算。`check_application` 编译期校验；运行时登记到该 Application 的 PortBank。用户不写 `connect()`、不写 Wire。
- 相机既给检测又给录制：两个 Topic（`RawImage`、`RecordImage`），两次显式 `send`，不是一条线扇出。相机没有 GlobalBus，不写 GlobalMemory。
- 有 GlobalBus 能力的组件在 `init()` 里 `CREATE_GLOBAL_BUS(slot)`，指针绑到那份 GlobalMemory；带时间戳，读时查表。
- LocalBus：`init()` 里 `CREATE_LOCAL_BUS(slot)`；当前槽，不查时间。

## 直连与分支

单条 Wire 只连接一对端口。普通流水线只保留最新值，慢消费者可能跳帧。若发送方必须等待接收确认，使用 [可靠交付](api/ports.html)。分发时可以共享同一份载荷，但每条输出仍需要独立的 Topic。

```mermaid
classDiagram
  class IPort {
    Type
    Topic
    slot handle
    generation
  }
  class InPort {
    get()
    generation()
  }
  class OutPort {
    send()
  }
  IPort <|-- InPort
  IPort <|-- OutPort
  class enable_port {
    send_Topic()
    get_Topic()
    input_generation()
  }
  class Module {
    run()
  }
  InPort <|-- enable_port
  OutPort <|-- enable_port
  enable_port <|-- Module
```

```mermaid
sequenceDiagram
  participant Trig as Trigger
  participant RunFn as run
  participant Out as OutPort
  participant In as InPort
  Trig->>RunFn: 触发成立立刻 run
  RunFn->>Out: send Topic
  Out->>In: Wire 同一句柄
  Note over In: get 读当前值
```

运行时切换数据路径见 [路由与分支](api/router.html)。

## 跨模块共享

用帧的时间戳查找对应姿态。精确匹配失败时，由业务决定跳过本帧还是采用其他策略。写入共享状态不会触发下游计算。

```mermaid
sequenceDiagram
  participant RunFn as run
  participant B as GlobalBus_same_as_GlobalMemory
  RunFn->>B: put t handle
  Note over B: 写入这一份时间表
  RunFn->>B: at t
  B-->>RunFn: handle 或 miss
```

## 模块内状态

同一模块中的多个过程可以共享一个当前值。只有单个过程需要的数据直接放在该过程的成员中。局部存储没有历史记录，也不提供跨线程同步。

```mermaid
classDiagram
  class GlobalBus {
    put_t_handle
    at_t
  }
  class LocalBus {
    put_handle
    get()
  }
  class IMemory {
    Type
    Topic
  }
  class GlobalMemory {
    samples
  }
  class LocalMemory {
    handle
  }
  IMemory <|-- GlobalBus
  IMemory <|-- LocalBus
  GlobalBus <|-- GlobalMemory
  LocalBus <|-- LocalMemory
  Module --> GlobalBus : ref
  Module --> LocalBus : ref
  Process --> LocalBus : ref
```

## 如何选择

| 场景 | 机制 | 未及时读取的影响 |
|---|---|---|
| 连续图像 | 普通 Port | 新帧覆盖旧帧 |
| 需要确认的请求 | 可靠交付 Port | 发送方等待确认 |
| 按拍摄时刻查姿态 | GlobalBus | 样本淘汰后查询为空 |
| 跟踪状态机 | LocalBus | 只能取得当前值 |

存储权限、时间戳和句柄生命周期见 [总线与存储](api/memory.html)。
