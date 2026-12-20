# 业务工程分层

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [组件与装配](api/components.html)

本文约束**使用 TacT 的业务工程**怎么分目录。组件层级仍以 [Axioms.md](Axioms.md) 为准：Application、Module、Process、Device、Initial、Router 的能力包不变。

TacT 只规定组件与数据路。业务代码再分成三层，避免算法、Topic 和装配混在同一目录。

## 三层

| 层 | 职责 | 接口 |
|----|------|------|
| Methods | 算法 | 任意来源、任意形式。`cv::Mat`、自定义结构、普通函数、已有类方法都可以。不出现 `tact::`、Topic、Port、Bus。 |
| Modules | TacT 组合与格式兼容 | Module / Process / Device。从 Port / Bus 取出载荷，转成 Methods 需要的输入；再把 Methods 的输出装回 Topic 载荷。 |
| Application | 串联 | 只装配 Modules（以及 Device / Initial），形成完整程序。不写算法，不直接调用 Methods。 |

```mermaid
flowchart TB
  app[Application]
  modules[Modules]
  methods[Methods]
  driver[Driver]
  app --> modules
  modules --> methods
  methods --> driver
```

依赖只能自上而下：`apps → modules → methods → Driver / tools`。

- Methods 不得 include `modules/` 或 TacT。
- Modules 可以 include Methods。
- Application 只 include Modules / Device / Initial。

## Methods

只负责计算。前后接口不受 TacT 约束，也不必为了进管线而改成统一载荷。

允许：`Solver::solve(Armor &)`、`YOLO::infer(cv::Mat)`、`Tracker::track(std::list<Armor> &, time_point)`。

禁止：`tact::`、`CREATE_GLOBAL_BUS`、Topic 标签、`InPort` / `OutPort`。

## Modules

负责把 Methods 接到 TacT 上。

- 声明端口和共享状态。Topic 用 `tact::Topic<"Name">` 写在端口 / Bus 上，不必另建空结构体头文件。名称按数据含义选取，见 [Topic 命名规范](Guideline.md#topic-命名规范)。
- 在 Process / Module 的 `run` 里做格式转换：例如从 `ArmorFrame` 取出 `Armor` 列表，调用 `Solver::solve`，再写回帧并 `send`。
- 不把算法公式写进 Module；算法实现留在 Methods。

## Application

进程装配根。成员是下一层组件，`init()` / `spin()` 驱动整棵树。开火判断、PnP、EKF 不写在 Application 里。

## 与组件层级的关系

Methods **不是** TacT 组件。它不是 Plugin，不进 `init_tree`。

`module/` 里的类型才是 `tact::Module` / `Process` / `Device`。示例根目录只放 `main` 与 `application.hpp` / `application.cpp`。
