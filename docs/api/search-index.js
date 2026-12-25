// 按页面章节组织离线搜索数据。
const sections = [
  [
    "Architecture.html",
    "总体架构",
    "TACT： Topics Are Compile-time Types. 命名空间 tact 。 公理与定义见 Axioms.md 。六种层级的特点见 Layers.md 。本文约束分层与术语。数据流见 Dataflow.md ，触发见 Trigger.md ，封装见 Encapsulation.md ，线程持有见 Thread.md 。业务工程的 Methods / Modules / Application 目录约定见 ProjectLayers.md 。 "
  ],
  [
    "Architecture.html#s0",
    "总体架构 / 组件",
    "组件 装配单位都是组件 ： IPlugin ，经 Plugin<Parent, Layer, 能力...> 打开一组能力。App / Module / Process / Initial / Router / Device 是同一类事物的不同层级，不是多套对象模型。定义见 Axioms.md 。 是组件 ：App、Module、Process、Initial、Router、Device。能被上一层包含。 不是组件 ：Port、Trigger、Memory、Bus、Wire、Highest。它们是能力、实现细节或哨兵。 链条 ： Highest （无实例）→ Application → Module | Device | Router | Initial。 Process 只挂 Module，与 Module 不平级。 parent() 得直接上层， highest() 得链顶 Application。Plugin 构造时把子组件登记到父节点，供 init_tree / spin / struct_info 递归；子表不是用户 API。 能力组合 ：各层默认能力与模板声明见 组件与装配 。 线程 ：只有 Module 的线程由框架创建和 join。Trigger 只存在于有框架线程的 Module。Device 可有自持线程，框架看不见。见 Thread.md 。 "
  ],
  [
    "Architecture.html#s1",
    "总体架构 / core 与现成实现",
    "core 与现成实现 tact/ 分成概念层和现成实现，具体业务放在框架之外（ examples/ 和用户自己的模块）。依赖只能自上而下：业务 → component / memory / trigger / port → core，业务也可以直接依赖 core。component 可以 include tact/port/ ；port / memory / trigger 互不 include。 层 放什么 判定 core 概念：Plugin / Layer / enable_*、Bus 接口、 imemory 、 memory_bank 、 IPort 、 check/ 、Trigger 契约类、 data/ 没有它框架不成立，换任何业务都不用改它 component Application / Module / Process 、 Initial 、 Parameter 、 Server 、 Router / DataFanout / DataSelector 、 Device ； ParamTable 现成组件 port InPort / OutPort 、 RequestPort / ResponsePort 、 PortBank 、 enable_wire 现成端口 memory GlobalMemory / LocalMemory 、 memory.hpp 现成存储 trigger Timer 、 InputTrigger<Topic> ； impl/task_loop.hpp 现成触发器 业务 examples/ 、装甲板识别、EKF 等 不进 tact/ 用户入口是 tact/tact.hpp 。core 不得 #include \"tact/component / \"tact/memory / \"tact/trigger / \"tact/port / \"tact/tact.hpp\" （不含 tact/core/memory 、 tact/core/trigger 、 tact/core/port ）。component / memory / trigger 不得互相 include；port 不得 include 那三份。也不得 include 总头，也不得依赖 examples/ 或 tests/ 。 默认 Memory 通过 core 里声明、memory 目录里定义的 trait 注入： global_memory_impl<Type, Topic> / local_memory_impl<Type, Topic> 在 tact/core/memory/memory_bank.hpp 只声明。 tact/memory/global_memory.hpp 补定义，默认时间表容量 16； LocalMemory 同理。 CreateGlobalBus 的翻译单元必须见到 tact/memory/memory.hpp （ #include \"tact/tact.hpp\" 已带上）。漏 include 时 memory_bank 会 static_assert 提示该路径。 Trigger 契约类留在 core（ ITrigger / SelfTrigger / SignalTrigger ）。带 DriveTopic 的 Trig 由 core 的 enable_trigger 听对应 InPort。 Timer 、 InputTrigger<Topic> 与 TaskLoop 在 tact/trigger/ 。 Application / Module / Process / Device 在 tact/component/ ；用户仍可用 Plugin<...> 自己拼一套。 "
  ],
  [
    "Architecture.html#s2",
    "总体架构 / 术语",
    "术语 用户 API 三套，不要混用： 名字 用户看见 实现 干什么 直连 InPort / OutPort Wire 跨 Module 管线，1-1，不保留历史，慢消费者可能跳帧 跨 Module 存储 GlobalBus<Type, Topic> * GlobalMemory<Type, Topic> （Bank 懒创建） 坐标系、底盘等，有戳、查表 模块内存储 LocalBus<Type, Topic> & LocalMemory<Type, Topic> （Bank 懒创建） 状态机等，当前槽、不查时间 GlobalMemory : GlobalBus ， LocalMemory : LocalBus 。槽不在访问口类型上。 IMemory 只是存储设计基类，不是用户写的类型。 算法由业务代码自行管理。TacT 的组件树止于 Process，算法对象不参与注册、调度或结构导出。 下文若写「不是 ROS / DDS 总线」，指网络中间件，不是类型 GlobalBus / LocalBus 。 "
  ],
  [
    "Architecture.html#s3",
    "总体架构 / 目标",
    "目标 面向 RoboMaster 机载视觉：单进程、高频率、低延迟。整体是一套模块化计算框架。 数据三条路： 直连 ：Module 经 enable_port 公开继承 InPort<Type, Topic> / OutPort<Type, Topic> 。Application 按 Topic 接成 Wire 。数据直接转移， 不保留历史，慢消费者可能跳帧 。不进 Memory。入口是 run 。 跨 Module 存储 ：有 GlobalBus 能力的组件写 GlobalBus<Type, Topic> * 。 init() 里 host.CreateGlobalBus<Type, Topic>() ，落到 App 的 enable_memory<Global> 。查时间可能有损失。带初值用 Initial 的 init_memory 。 模块内存储 ：有 LocalBus 能力的组件写 LocalBus<Type, Topic> * 。 init() 里 host.CreateLocalBus<Type, Topic>() ，落到 Module 的 enable_memory<Local> 。Local 也是 Bus ，作用域不同。 它不是通信中间件，不是 ROS / DDS，也不是跨进程/跨机器的总线。需要出进程时，在边界上另做适配，不把网络语义做进 GlobalMemory。 "
  ],
  [
    "Architecture.html#s4",
    "总体架构 / 计算分层",
    "计算分层 从外到内。App 层组件带全局 Memory 与 enable_wire ，再 组合 下一层 Module 组件。每个 Module / Process 构造时收 Parent & 。Module 经 mixin 带 Trigger 与端口； run 是入口，无 Port 参数。相同 Port Topic 的 In/Out 由 check_application 在编译期校验 1-1，Module 构造时登记到本 Application 的 PortBank 配成 Wire。Process 没有 Port ，经 parent() 追溯 Bus。见 Encapsulation.md 。  层 职责 Application Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application, Global>, enable_wire> 。组合各 Module / Device / Router / Initial，构造时全部收 *this 。Port 登记到本实例 PortBank，不手写 connect() 。 init() 串行走整树。 spin_once / spin / struct_info 在 IPlugin 上。应用根继承 tact::Application<直接子组件...> 。见 Encapsulation.md 。 Module Module<Parent, Trig, Ports...> 。入口是无参 run 。一律混 enable_thread 。mixin 调用必须写 this->Port::get<Topic>() / this->Port::send<Topic>() / this->Trigger::period() ；Bus 绑定用 CREATE_GLOBAL_BUS(slot) 。见 Encapsulation.md 。 Trigger Module 框架线程的停车位。 enable_trigger<Derived, Trig> 只存在于 Module。契约：自触发、输入、信号触发；预设 InputTrigger<Topic> 听该 InPort。见 Trigger.md 、 Axioms.md 。 enable_thread 声明框架线程。只有 Module 可混入。 Application::spin() 只给带此能力的直接子组件开线程并 join。见 Thread.md 。 Device Device<Parent, Ports...> 。Port（可空）+ Local Memory + 两种 Bus。无 Trigger，无 enable_thread 。设备循环在用户代码里起，由用户在 request_stop 里停并 join。见 Axioms.md 、 Layers.md 。 Initial Initial<Parent> 。无 Port、无 Trigger、无线程。只在 init() 跑一次。 init_memory 创建带初值的 GlobalMemory。 Task 即 run 及其内部 Process。状态机 idle / busy / shutdown 在 Trigger。框架线程只看 enable_thread 。输入 / 信号用 TaskLoop 。不是独立抽象类。 Process Process<Parent> 。Module 里的一段过程。无 Port、无 Trigger、无 enable_thread 。 parent() 追溯。由父 run() 同步调用。 不允许为了给某个算法喂数据，去改整条函数调用链。沿管线的数据从 Port 进来；坐标系经 Module 上的 GlobalBus 取，再作为值传给 Process；状态机由 Process 从 LocalBus 取。 "
  ],
  [
    "Architecture.html#s5",
    "总体架构 / 数据分层",
    "数据分层 Port / Wire 1-1 直连。用户写 InPort/OutPort，实现是 Wire。不保留历史，慢消费者可能跳帧 GlobalBus / GlobalMemory 用户写 GlobalBus*；init 里 CreateGlobalBus。有戳、查表 LocalBus / LocalMemory 用户写 LocalBus*；init 里 CreateLocalBus。当前槽、不查表 PrivateData 与某个 Process 一一对应的私有状态（只存在于设计）  Port / Wire ： InPort<Type, Topic> / OutPort<Type, Topic> 一对一。实现边是 Wire。数据直接转移。交到的就是发出的那份句柄，无记忆、不查时间、不进存储。Process 之间没有 Port。 GlobalBus / GlobalMemory ：同一对象： GlobalMemory 继承 GlobalBus 。组件成员是 GlobalBus<Type, Topic> * 。 init() 里第一次 host.CreateGlobalBus<Type, Topic>() 时在 App 的 Bank 创建。有记忆，必须带时间戳并查时间表。典型：坐标系、底盘状态。没有 GlobalBus 能力的组件不能碰。带初值只能用 Initial 的 init_memory 。 LocalBus / LocalMemory ：同一对象： LocalMemory 继承 LocalBus 。也是 Bus，作用域是本 Module。 init() 里第一次 host.CreateLocalBus<Type, Topic>() 时在 Module 的 Bank 创建。有记忆，可以无时间戳、不查时间表。典型：状态机。 PrivateData ：与 Process 一一对应，是该 Process 的私有状态， 不进 LocalMemory / GlobalMemory、也不是 Port 。只出现在设计图里，框架不实现该类型。写代码时就是 Process 的成员。 函数临时量既不进存储，也不叫 PrivateData；进 Port 时应 std::move 或送 DataHandle ，左值 send 会拷贝并打 deprecated warning。 "
  ],
  [
    "Architecture.html#s6",
    "总体架构 / 设计原则",
    "设计原则 编译期 check_application 按 Port Topic 校验一对 InPort / OutPort ；运行时在该 Application 的 PortBank 上配对成 Wire。初始化不手写 Memory 成员；有 Bus 能力的组件在 init() 里 Create*Bus 。运行时走最短数据访问路径。 取舍顺序，前者压过后者： 数据正确与线程安全 有效载荷零拷贝：热路径 send(T&&) 或 send(DataHandle) ；Fanout / Selector 共享句柄。左值 send 会拷 T 并 deprecated warning 低延迟与低抖动 内存使用可控 编译期类型安全 开放和扩展灵活 实现简单、可维护 普通 Port 保留最新值，需要逐次确认时使用可靠交付端口。经 GlobalBus 读 GlobalMemory 时允许付出查时间的代价。不为了「设计模式」而设计模式。不为尚未出现的需求引入过度抽象。使用 C++20，初期不依赖 ROS、DDS 等大型通信框架。 "
  ],
  [
    "Architecture.html#s7",
    "总体架构 / 初始化与运行",
    "初始化与运行 构造时登记组件和端口，初始化时绑定共享存储。运行时通过已确定的端口和总线访问数据，避免按名称查找 Topic。参见 生命周期与线程 。 "
  ],
  [
    "Axioms.html",
    "公理与定义",
    "以下规则用于判断组件归属、线程边界与通信方式。具体选型见 组件层级 ，线程的创建和回收见 线程管理 。 "
  ],
  [
    "Axioms.html#s0",
    "公理与定义 / 公理",
    "公理 A0. 装配单位都是组件。 一切可被包含的对象都是 IPlugin ，经 Plugin<Parent, Layer, 能力...> 打开能力。Port、Trigger、Memory、Bus、Wire、Highest 不是组件。 A1. Module ⇔ 框架线程 ⇔ Trigger。 三者同在或同不在。 有 Trigger，是因为 Module 持有一条 框架线程 ： wait 把这条线程挂起，门铃 / notify 叫醒，再 run 一拍。 没有框架线程，就没有 Trigger。 只有 layer::Module 可混 enable_trigger 、 enable_thread 。 Application::spin() 只给 owns_thread() 为真的直接子组件开线程，并在停机后 join。那条线程就是该 Module 的框架线程。 每个 Module 都有框架线程。同线程上的后续计算是 Module 内的 Process，不是另一种 Trigger。 A2. 框架线程与自持线程不是同一种东西。 框架线程 ： enable_thread 声明、 spin() 创建、 request_stop 叫醒 wait 、 spin() join。诊断 JSON capabilities 含 \"thread\" 。 自持线程 ：Device（或用户代码）自己 std::thread / SDK 回调。框架不创建、不调度、不 join。不混 enable_thread ，JSON 不含 \"thread\" 。 「只有 Module 可以持有线程」精确含义： 只有 Module 的线程由框架创建和 join。 Device 可以有线程，框架看不见。 A3. 一个 Module 的 run / 端口，全局至多一条内核线程在碰。 框架循环和自持不得叠在同一个 Module 上。Device 的内部循环只允许 send 、写自己拿到的 Bus，或调自己的 run() 当一拍；禁止去调别的 Module 的 run() 。 A4. run() 永远是一拍。 不循环、不 wait 、不 join 。循环在框架的 spin() （ wait → run ）或 Device 自己的内部线程里。 A5. Port 按 Topic 1-1。 同一 Application 内每个 Topic 恰好一对同种端口（ OutPort / InPort 或 ResponsePort / RequestPort ），Type 相同。一对多 / 多对一用 Router 做 get 再 send ，不把一条 Wire 接到多个 In。Process 无 Port，不进这张表。 A6. 无 Trigger 的组件，框架不驱动其持续运行。 Router / Initial / Device 的 app.spin() 都跳过。Router 要跑，必须由某条已存在的执行流同步调 run() 。Device 要跑，靠自持线程。Initial 只在 init() 跑一次。Process 要跑，由父 Module::run() 同步调用。 "
  ],
  [
    "Axioms.html#s1",
    "公理与定义 / 定义：层级",
    "定义：层级 链条： Highest （无实例）→ Application → Module | Device | Router | Initial。 Process 只挂 Module，与 Module 不平级。 层级 是什么 Application 链顶。Global Memory、GlobalBus、PortBank（ enable_wire ）。给子 Module 开框架线程。自己无 Trigger、无 enable_thread 。 Module 有 Port、有 Trigger、有框架线程。可有 Local Memory 与两种 Bus。计算单元。入口 run() 。 Process Module 里的一段过程。无 Port、无 Trigger、无 enable_thread 。可用 Bus（沿 parent() 追溯）。由父 run() 同步调用。 Initial 一次性准备。无 Port、无 Trigger、无线程。只在 init() 跑一次。可 GlobalBus。 init_memory 只能写在本类型上。 Router 端口合并 / 分发（DataFanout / DataSelector）。有 Port，无 Trigger，无线程。 spin_once() = run() 。持续跑须由 Module 同步调用。 Device 可有 Port（可空）、Local Memory 与两种 Bus。无 Trigger，无 enable_thread 。框架不 spin 、不 join。设备循环可 send / 写 Bus； request_stop 里用户停 SDK 并 join。 spin_once 保持默认空。 "
  ],
  [
    "Axioms.html#s2",
    "公理与定义 / 定义：能力与执行",
    "定义：能力与执行 能力 ： enable_port / enable_trigger / enable_thread / enable_memory / enable_bus / enable_wire 。没打开的能力在该类型上不存在。 Trigger ：Module 框架线程的停车位，不是通用事件总线。三种契约：Self / Input / Signal（Timer 派生 Self）。 enable_thread ：声明「请 spin() 给我开一条内核线程」。不是「这个对象进程里存在某条线程」。 init() / init_tree() ：一次性准备。构造只登记与 install_ports 。 app.init() 串行走整树（先本节点 init() 再子组件），走完才允许 run / spin / spin_once 。Create*Bus、参数初值、Device 自持线程都写在 init() 。 spin() ：持续跑。App 上 = 给 owns_thread 子组件开线程；Module 上 = wait → run 直到 stop。 spin_once() ：一拍。App 按子表递归；Module / Router 等于 run() ；Device / Initial / Process 默认空。 request_stop() ：置停、叫醒 wait 、递归子组件。框架随后 join 的只是 spin() 开出来的线程。Device 必须在自己的 override 里 join 自持线程。 "
  ],
  [
    "Axioms.html#s3",
    "公理与定义 / 定义：数据",
    "定义：数据 Port / Wire ：跨组件直连，1-1，无记忆。用户写 In/Out，实现是 Wire。只出现在 Application 的 Module / Router / Device 上。 GlobalBus / LocalBus ：有记忆的存储口。Create*Bus 写在 init() ，按类型取指针或句柄。带初值的创建（ init_memory ）只能在 Initial 上。Module / Device / Process / Initial 按各自能力使用。 Topic ：编译期类型。C++20 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成类型，两端写同一个名字就是同一个 Topic。热路径按类型访问。示例与新代码都用字符串 Topic。 参数 ： Parameter Module 维护的共享表。启动时把 YAML 展平成 ParamTable ，整份配置只占一条 GlobalBus<ParamTable, Topic<\"ParamTopic\">> 。表内键是点号路径字符串，例如 source.amplitude 。 get(key) 返回该键上变量的引用。 "
  ],
  [
    "Axioms.html#s4",
    "公理与定义 / 换手",
    "换手 Device 内部线程 send → Wire 门铃 → 下游 Module + InputTrigger 的 wait 醒来 → 框架线程 run 。这是外星线程进入框架世界的唯一正规边界。 相机 ioctl 堵在 run() 里、由 spin() 开线程的，仍是 Module + SelfTrigger ，不是 Device。  "
  ],
  [
    "Axioms.html#s5",
    "公理与定义 / 已知例外",
    "已知例外 TaskLoop ：与 Module::spin() 重复的第二种开线程 API。本轮不删。 SelfTrigger 的 wait 为空 ：框架线程若 run() 不阻塞会空转。合法用法是 run() 内阻塞 IO，或改用 Device。 "
  ],
  [
    "Axioms.html#s6",
    "公理与定义 / 禁止",
    "禁止 Device / Router / Initial / Process / Application 混 enable_thread 或 enable_trigger 。 未 Application::init() 就 run / spin / spin_once 。 Module / Device 上调用 init_memory （没有这个成员）。 Process 混 Port（不接线、不进 PortBank）。 自持的设备循环调用其它 Module 的 run() 。 把 Process 做成 Application 子组件，与 Module 平级。 "
  ],
  [
    "Layers.html",
    "组件层级与选型",
    "本文介绍六种层级的特点。什么允许、什么禁止，仍以 Axioms.md 为准。能力包与目录见 Architecture.md。谁开线程见 Thread.md。何时 run 见 Trigger.md。怎么装配见 Encapsulation.md。数据三条路见 Dataflow.md。 六种层级是同一类组件的不同标签，不是六套对象模型。差异只来自打开了哪些能力、以及谁负责反复调用 run()。 不是组件的东西：Port、Trigger、Memory、Bus、Wire、Highest。它们不是一层。  链条：Highest → Application → Module | Device | Router | Initial。Process 只挂 Module，与 Module 不平级。 "
  ],
  [
    "Layers.html#s0",
    "组件层级与选型 / 对照",
    "对照  层级 挂在哪 Port Bus Trigger 框架线程 谁反复调 run Application 链顶 接线表 enable_wire Global 无 无（给子 Module 开） 不跑自己的计算 Module Application 有 Global + Local 有 有 enable_thread spin()：wait → run Process Module 无 沿 parent() 追溯 无 无 父 Module::run() 同步调用 Initial Application 无 Global；独有 init_memory 无 无 不反复跑，只 init() 一次 Router Application 有 无 无 无 某条已有执行流同步调；spin_once = run Device Application 可空 Global + Local 无 无 用户自己的设备循环里调 run / send；app.spin() 跳过  默认能力组合见 组件与装配。没打开的能力在该类型上不存在。 Bus 是口，Memory 是槽；有口不必有槽。 用户只调 Create*Bus。enable_memory 才是 Bank 宿主。Process / Initial 有 Bus、自己没有 Memory；Module / Device 的 GlobalBus 也落到 App 那一份槽上。Bank 不是用户写的类型。 "
  ],
  [
    "Layers.html#s1",
    "组件层级与选型 / 怎么选",
    "怎么选  要不要框架线程按时 wait → run？要 → Module。同线程后续步骤 → Process。 只在启动填一次共享初值？→ Initial。 只做端口一对多 / 多对一，不碰 Bus、不占线程？→ Router。 执行流在 SDK / 驱动手里，要 send 或写 Bus，但不要框架线程？→ Device。 装配根 → Application。  禁止（详见公理）：  Device / Router / Initial / Process / Application 混 enable_thread 或 enable_trigger。 把 Process 做成 Application 的子组件，与 Module 平级。 Module / Device 上调 init_memory。 自持的设备循环调用其它 Module 的 run()。 未 Application::init() 就 run / spin / spin_once。  "
  ],
  [
    "Layers.html#s2",
    "组件层级与选型 / 容易混淆的选择",
    "容易混淆的选择  Module 与 Device。需要框架安排等待和唤醒时选 Module。SDK 已持有循环时选 Device，由设备管理停止和回收。 Module 与 Process。检测后紧接着解算，且两步共享同一线程时，把解算放进 Process。若两者需要独立调度，则分成两个 Module。 Router 与 Module。只按控制值分发或选择数据时使用 Router。需要读取共享状态才能决定路径时，由 Module 计算控制值。 Initial 与 Parameter。只写一次的共享初值交给 Initial。需要加载 YAML 或在线更新时使用 Parameter。  "
  ],
  [
    "Dataflow.html",
    "数据流机制",
    "一帧图像要送到下游，使用 Port。检测要查询拍摄时刻的云台姿态，使用 GlobalBus。跟踪器只需要记住上一拍的内部状态，使用 LocalBus。 "
  ],
  [
    "Dataflow.html#s0",
    "数据流机制 / 总图",
    "总图 实线是直连（Port，实现是 Wire），边上的名字是 Port 的 Topic。虚线是 GlobalBus，与 GlobalMemory 同一对象。一条实线只进一个下游，不在图上分叉。   实线：相同 Topic 的一个 OutPort<T, Topic> 与一个 InPort<T, Topic> 配成 Wire（1-1）。check_application 编译期校验；运行时登记到该 Application 的 PortBank。用户不写 connect()、不写 Wire。 相机既给检测又给录制：两个 Topic（RawImage、RecordImage），两次显式 send，不是一条线扇出。相机没有 GlobalBus，不写 GlobalMemory。 有 GlobalBus 能力的组件在 init() 里 CREATE_GLOBAL_BUS(slot)，指针绑到那份 GlobalMemory；带时间戳，读时查表。 LocalBus：init() 里 CREATE_LOCAL_BUS(slot)；当前槽，不查时间。  "
  ],
  [
    "Dataflow.html#s1",
    "数据流机制 / 直连与分支",
    "直连与分支 单条 Wire 只连接一对端口。普通流水线只保留最新值，慢消费者可能跳帧。若发送方必须等待接收确认，使用 可靠交付。分发时可以共享同一份载荷，但每条输出仍需要独立的 Topic。   运行时切换数据路径见 路由与分支。 "
  ],
  [
    "Dataflow.html#s2",
    "数据流机制 / 跨模块共享",
    "跨模块共享 用帧的时间戳查找对应姿态。精确匹配失败时，由业务决定跳过本帧还是采用其他策略。写入共享状态不会触发下游计算。  "
  ],
  [
    "Dataflow.html#s3",
    "数据流机制 / 模块内状态",
    "模块内状态 同一模块中的多个过程可以共享一个当前值。只有单个过程需要的数据直接放在该过程的成员中。局部存储没有历史记录，也不提供跨线程同步。  "
  ],
  [
    "Dataflow.html#s4",
    "数据流机制 / 如何选择",
    "如何选择  场景 机制 未及时读取的影响 连续图像 普通 Port 新帧覆盖旧帧 需要确认的请求 可靠交付 Port 发送方等待确认 按拍摄时刻查姿态 GlobalBus 样本淘汰后查询为空 跟踪状态机 LocalBus 只能取得当前值  存储权限、时间戳和句柄生命周期见 总线与存储。 "
  ],
  [
    "Thread.html",
    "线程持有与停机",
    "本文约束谁创建、谁 join 内核线程。公理见 Axioms.md 。层级特点见 Layers.md 。分层见 Architecture.md 。何时调用 run 见 Trigger.md 。装配见 Encapsulation.md 。 Trigger 只存在于有框架线程的 Module （A1）。 enable_trigger 是那条框架线程的停车位。是否由 Application::spin() 开一条内核线程，只看有没有混入 enable_thread 。 框架线程与自持线程不是同一种东西（A2）：前者框架创建并 join，诊断 JSON 含 \"thread\" ；后者 Device 自己持有，框架看不见。 "
  ],
  [
    "Thread.html#s0",
    "线程持有与停机 / 谁可以持有线程",
    "谁可以持有线程 组件 enable_thread spin() 开线程 私有线程 Module（SelfTrigger / InputTrigger / SignalTrigger / Timer） 有 是 否 Application 无 否（它给子 Module 开线程） 否 Process 无 否 否 layer::Initial 无 否 否 layer::Router （DataFanout / DataSelector） 无 否 否 layer::Device 无 否 可以；框架不创建、不 join 编译期钉死：只有 layer::Module 允许混 enable_thread 或 enable_trigger 。给 Device / Router / Initial / App / Process 混入会 static_assert「只有 Module 可以持有线程」或「只有 Module 可以持有 Trigger」。 "
  ],
  [
    "Thread.html#s1",
    "线程持有与停机 / 启动与停止",
    "启动与停止 先串行完成组件初始化。同步测试时按登记顺序执行一拍；持续运行时，每个 Module 有自己的等待循环。Router 和 Process 由已有执行流调用。 停止请求会唤醒等待中的模块。设备必须自行停止 SDK 并回收私有线程。等所有停止调用和运行线程都返回后，再销毁组件。 "
  ],
  [
    "Thread.html#s2",
    "线程持有与停机 / 与 Port 的关系",
    "与 Port 的关系 Sink 等 Module 可以听数据门铃并占框架线程。DataSelector / DataFanout 做端口合并 / 分发，不占线程。Device 从自持线程 send ，不占框架线程。控制线是普通 InPort ，不是 Router 上的 InputTrigger 。 "
  ],
  [
    "Thread.html#s3",
    "线程持有与停机 / 并发读取",
    "并发读取 跨线程或跨多次读取保留载荷时，应持有独立的共享句柄。同一线程再次读取同一对象时，先前裸指针或引用的保护可能被替换。具体有效期见 总线与存储 。 "
  ],
  [
    "Trigger.html",
    "触发机制",
    "本文约束何时调用 Module 的 run。公理见 Axioms.md。分层见 Architecture.md，数据走 Port / Wire、GlobalBus / LocalBus 见 Dataflow.md，封装见 Encapsulation.md，谁持有内核线程见 Thread.md。 Trigger 是 Module 框架线程的停车位：wait 挂起这条线程，门铃 / notify 叫醒，再 run 一拍。不运数据：图像、检测走 Port；坐标系经 GlobalBus；状态机走 LocalBus。只有 Module 可混 enable_trigger。Router / Initial / Device 无 Trigger。框架是否开线程看 enable_thread，见 Thread.md。 "
  ],
  [
    "Trigger.html#s0",
    "触发机制 / 潜在线程与状态机",
    "潜在线程与状态机 每个 Module 的 Task（run 所在的执行流）有 idle / busy / shutdown 状态。框架线程只看 enable_thread，见 Thread.md。  每个 Module（自触发 / 输入 / 信号）混了 enable_thread：Application::spin() 开一条会等待的内核线程。 Process 不占新线程、也没有 Trigger：由父 Module::run() 同步调用。 Router / Initial / Device 无 Trigger，也无 enable_thread。Device 的持续运行靠自持线程。  触发一旦成立，立刻进入 run，不等调度器排队。不要做成 ROS executor，不要按名字注册 callback。 线程状态：  状态 含义 idle 在 Trigger 上等待 busy 正在执行 run（包括同步调用内部 Process） shutdown 正在/已经停，不再接触发  自触发 Module 的框架 wait() 为空，run() 必须自己阻塞（ioctl 等）；否则 spin() 空转。SDK 回调线程应写成 Device，不要挂 SelfTrigger。  "
  ],
  [
    "Trigger.html#s1",
    "触发机制 / 如何选择等待条件",
    "如何选择等待条件  事件 触发方式 典型场景 设备调用自身阻塞 SelfTrigger 相机等待下一帧 固定时间间隔 Timer 周期采样、控制 指定端口有新数据 InputTrigger 图像到达后检测 外部明确通知 SignalTrigger 重置状态  信号只负责唤醒，数据通过端口或总线传递。自触发模块若没有阻塞操作，会持续占用 CPU。定时器已经负责等待，业务计算中避免重复休眠。   "
  ],
  [
    "Trigger.html#s2",
    "触发机制 / 流水线前后频率不同",
    "流水线前后频率不同 下游更快时，它会等待指定输入更新。上游更快时，普通端口会覆盖旧帧。若业务要求逐次确认，应选择 可靠交付，并保证接收方能够独立运行。 "
  ],
  [
    "ProjectLayers.html",
    "业务工程分层",
    "本文约束使用 TacT 的业务工程怎么分目录。组件层级仍以 Axioms.md 为准：Application、Module、Process、Device、Initial、Router 的能力包不变。 TacT 只规定组件与数据路。业务代码再分成三层，避免算法、Topic 和装配混在同一目录。 "
  ],
  [
    "ProjectLayers.html#s0",
    "业务工程分层 / 三层",
    "三层  层 职责 接口 Methods 算法 任意来源、任意形式。cv::Mat、自定义结构、普通函数、已有类方法都可以。不出现 tact::、Topic、Port、Bus。 Modules TacT 组合与格式兼容 Module / Process / Device。从 Port / Bus 取出载荷，转成 Methods 需要的输入；再把 Methods 的输出装回 Topic 载荷。 Application 串联 只装配 Modules（以及 Device / Initial），形成完整程序。不写算法，不直接调用 Methods。   依赖只能自上而下：apps → modules → methods → Driver / tools。  Methods 不得 include modules/ 或 TacT。 Modules 可以 include Methods。 Application 只 include Modules / Device / Initial。  "
  ],
  [
    "ProjectLayers.html#s1",
    "业务工程分层 / Methods",
    "Methods 只负责计算。前后接口不受 TacT 约束，也不必为了进管线而改成统一载荷。 允许：Solver::solve(Armor &)、YOLO::infer(cv::Mat)、Tracker::track(std::list<Armor> &, time_point)。 禁止：tact::、CREATE_GLOBAL_BUS、Topic 标签、InPort / OutPort。 "
  ],
  [
    "ProjectLayers.html#s2",
    "业务工程分层 / Modules",
    "Modules 负责把 Methods 接到 TacT 上。  声明端口和共享状态。Topic 用 tact::Topic<\"Name\"> 写在端口 / Bus 上，不必另建空结构体头文件。 在 Process / Module 的 run 里做格式转换：例如从 ArmorFrame 取出 Armor 列表，调用 Solver::solve，再写回帧并 send。 不把算法公式写进 Module；算法实现留在 Methods。  "
  ],
  [
    "ProjectLayers.html#s3",
    "业务工程分层 / Application",
    "Application 进程装配根。成员是下一层组件，init() / spin() 驱动整棵树。开火判断、PnP、EKF 不写在 Application 里。 "
  ],
  [
    "ProjectLayers.html#s4",
    "业务工程分层 / 与组件层级的关系",
    "与组件层级的关系 Methods 不是 TacT 组件。它不是 Plugin，不进 init_tree。 module/ 里的类型才是 tact::Module / Process / Device。示例根目录只放 main 与 application.hpp / application.cpp。 "
  ],
  [
    "StructView.html",
    "StructView 绘图设计规范",
    "本文说明静态结构图的目标样式与验收标准。现有绘图器尚未实现全部样式。导出方法、JSON 字段和命令行参数见 StructView API 参考。 从左向右追踪一帧数据，按总线编号查它依赖的状态，在容器内找负责处理的组件。 位置表达传输方向，边框色表达 Plugin 类别，线色和线型共同表达通信方式。图中不推断执行顺序、线程调度或实时流量。 "
  ],
  [
    "StructView.html#s0",
    "StructView 绘图设计规范 / 1. 应用分层与横向总线",
    "1. 应用分层与横向总线 默认横向视图从上到下分为四行。只显示应用中实际存在的组件，空的初始化行或总线行自动省略。 App 显示应用名，外框包围整个应用。 Initial 与 Parameter 并排显示，标明各自访问的共享量。已写入的槽位标注 WRITE，橙色实线箭头指向对应的 GlobalBus 格子。Parameter 在运行期仍可更新参数。 GlobalBus 按 | A | B | C | D | 分格横排。每格显示图内编号、Topic 和载荷类型。 Plugin 与数据流 沿 Port 从左到右排布。模块的接口使用白底，LocalBus 在所属模块内部横排。绿色编号对应上方的全局总线。Process 的全局访问合并到所属 Module，保留原始 JSON 中的访问者信息。  上图用组合示意展示四行布局。实际接线可对照 第 26 课 的双支路和 第 28 课 的全局、局部状态。 支路 采集 分发 计算 选择 接收 自瞄 Camera Split Aim Select Receiver 能量机关 同上 同上 Buff 同上 同上 Policy 通过 FrameRouteMask 控制分发，Switch 通过 CommandSelection 控制选择。两条控制线各自终止于对应的 Router。 "
  ],
  [
    "StructView.html#s1",
    "StructView 绘图设计规范 / 2. Plugin 层级与专用角色",
    "2. Plugin 层级与专用角色 Parameter 直接显示角色名。Server 同时显示角色和业务类名，例如 Server · EchoServer。分发与选择分别显示 DataFanout 和 DataSelector。模块内部的同步过程统一显示为 Process，并保留具体类型名。图底部只列出当前图使用的组件样式，最外层 Application 单独标注。  可编辑的多页 draw.io 文件 每个组件均提供同名 SVG 和 DOT 文件。这些图说明组件角色，实际接线见分级教程。独立图省略父子组件和跨组件接线。 类型 强调色 浅底 识别方式 Application #193956 #F1F5FA 最外层容器，包含各组件与共享存储 Module #265EAD #E4EEFF 普通计算模块，蓝色圆角容器 Parameter #8B460B #FFE7C7 参数模块，橙色容器与标签页形接口 Server #A52648 #FFE7EF 请求应答模块，玫红色容器与组件形接口 DataFanout #6444A1 #F2ECFF 分发路由器，标题标明 DataFanout DataSelector #4338A1 #E1E7FF 选择路由器，靛色切角框 Device #086959 #DCF5EE 设备，绿色卡片 Initial #875514 #FFF3D6 初始化组件，浅黄色卡片 Process #3667A4 #FFFFFF 模块内部的同步过程 每个 Plugin ID 只出现一次。无子节点的 Module 保留标题和端口，无连接的 Plugin 放在所属容器的独立区。能力按实际导出值用灰色文字列出。Highest、Wire、Trigger 不画成 Plugin。LocalBus 只显示实际创建的槽位，隐藏通用的局部存储和访问能力标签。 "
  ],
  [
    "StructView.html#s2",
    "StructView 绘图设计规范 / 3. 连线字典",
    "3. 连线字典 线宽与节距按 100% 显示的像素计。节距从实段开始，数字依次表示着色和留白长度。图例须画真实线样，长度至少 64 px，并配文字和端点。 关系 线色 线型 / 宽度 方向与端点 普通 Port #155BC0 实线 2 水平，实心三角指向接收端 可靠交付 Port #A13B24 双实线，各 1.5，中隙 2 水平，双线共用一个实心箭头 路由控制 Port #8A3DA5 点划线 8/3/2/3，宽 2 水平，空心三角指向控制入口 GlobalBus #007368 横向分格 绿色虚线从槽位接至 Module 外框，同一模块对同一槽位只接一次 初始化写入 #B45309 实线箭头 Initial 或 Parameter 指向写入的 GlobalBus 槽位 LocalBus #758CA6 浅色分格 仅在所属 Module 内列出 Topic 与载荷类型，不画接线 箭头沿实际传输方向。交付方式不明确时用单实线，图例标注“Port，交付方式未细分”。可靠交付与控制同时成立时，用双线加“控制”标签。 每条 Wire 对应一对端口，标出 Topic。相同端点间的不同 Topic 各占一轨。图像、检测结果和指令靠 Topic 或载荷名区分。 Initial::init_memory 和 Parameter 成功写入后，节点的 buses 项带有 writes: true。旧数据或普通绑定缺少这一标记时，不推断写入方向。无法识别的连接显示灰色问号，在图下注明原因。 "
  ],
  [
    "StructView.html#s3",
    "StructView 绘图设计规范 / 4. 布局与避让",
    "4. 布局与避让 定列。 仅用 Port 关系排左右顺序。每个节点放在最远前驱的下一列，平行分支共享列。环路先收成一组，组内按主路径展开，回边走底部独立水平通道，保留真实箭头。相同条件按节点 ID 排序。 定行。 主链居中，分支上下展开，汇合点对齐分支中线。短支路在末端停下。端口从右出、从左入，跨行只在列间短距离竖折。交叉处留白断开，禁止用连接点表示交叉。 定存储。 同名 Topic 若载荷、作用域或宿主不同，必须分开显示。每份存储只有一个主标签，写编号、Topic 和载荷。Global 放在 Application 顶部，Local 放在宿主内部底部。不同宿主的同名 Local 独立编号。 核对编号。 模块中使用 G1、G2 等编号对应本图的全局槽位。访问一至两项时同时标出 Topic，更多时横排编号。跨图比对请使用 Topic 与载荷类型。LocalBus 不标注具体访问者。 消除遮挡。 先交换同列分支顺序，再分配独立线轨，最后扩大列距或画布。总线不参与定列。不得为了竖直对齐而把共享存储的上下游堆在同一列。 采用 8 px 网格。画布边距 32，容器内边距 16，节点最小宽度 160，列间净距至少 96，泳道净距至少 48，平行线中心距至少 12。标题 16 px，正文 14 px，线标至少 12 px。Topic 放在线段中部的白底标签内，与折点、箭头至少相隔 8 px。长模板名按参数换行，短名冲突时恢复必要的命名空间。空间不足时扩大画布，保留字号。图例置于底部，分列展示组件和连线。 "
  ],
  [
    "StructView.html#s4",
    "StructView 绘图设计规范 / 5. 出图验收",
    "5. 出图验收 样例 检查方法 第 26 课 检查自瞄和能量机关两路均能追到 Receiver，两条控制线可独立追踪。 第 15 课 检查两条独立输出和一路掩码控制。 第 28 课 ProcessedFrame 保留在检测模块内，GimbalYaw 位于全局区，Process 没有虚构 Port。 同名存储与共享客户端 同 Topic 的 Pose 和 Velocity 各接对应存储；两个串联 Module 访问同一存储后仍左右排列。 导出与灰度 对照输入逐项核对 Plugin ID、Port 边和存储客户端集合。100% 下无线穿字、无标签裁切；去色后仍能靠标题、轮廓、线型和端点识别关系。 组件归属见 层级说明，通信约束见 数据流机制。 "
  ],
  [
    "components.html",
    "组件与装配",
    "默认能力包： 层级 默认 mixin App enable_memory<Global> + enable_bus<Application, Global> + enable_wire Module enable_port + enable_trigger + enable_thread + enable_memory<Local> + 两种 enable_bus Process 两种 enable_bus （无 Port、无 Trigger、无 Memory 能力，沿 parent() 追溯） Initial enable_bus<Global> （无 Port、无 Trigger、无线程；仅它有 init_memory ） Router enable_port （DataFanout / DataSelector；无 Trigger、无线程） Device enable_port （Ports 可空）+ enable_memory<Local> + 两种 enable_bus （无 Trigger、无 enable_thread ） CreateGlobalBus 是 enable_bus<Derived, Global> 的成员，落到带 enable_memory<Global> 的组件上创建槽。 CreateLocalBus 是 Local 成员。只有 Global 能力的 App 没有 CreateLocalBus 。有 enable_bus 不等于本节点有 Bank：Module / Device 的 GlobalBus 追溯到 App；Process 的 LocalBus 追溯到父 Module。 "
  ],
  [
    "components.html#s0",
    "组件与装配 / Application",
    "Application 进程里的装配根。类型上是带全局 Memory、GlobalBus 与接线表的组件，成员是下一层 Module / Device / Router / Initial。不继承 Module。 template <typename... Extra> class Application : public Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application<Extra...>, Global>, enable_wire, Extra...> {}; 职责： 打开 enable_memory<Global> ：第一次 CreateGlobalBus 时 Bank 懒创建槽（坐标系、底盘状态等，一份量一个实例） 打开 enable_wire （ tact/port/ ）：本实例一份 PortBank，带 Port 的子组件构造时把端口登记进来 Server 是现成 Module： RequestPort + ResponsePort ，用户只写 serve 。 Parameter 是现成 Module：启动时把 YAML 装进一张 ParamTable ，运行期按键改值 DataFanout / DataSelector 是 Router 组件：端口分发 / 合并，不占线程 Device 有 Port、Bus、Memory，无 Trigger；框架不 spin 、不 join 各 Module / Initial / Router / Device 构造都收 *this 不 手写 connect() ：PortBank 按 Topic 把唯一 Out 与唯一 In 配成 Wire。应用根继承 tact::Application<直接子组件...> 一拍跑整棵树： app.spin_once() （按成员构造顺序调各子组件的 spin_once / run ）。Process 仍由用户在父 run() 内部调用 struct Application : tact::Application<Camera, Fusion, Imu> {...}; Port 的 Wire 不走构造参数，也不走进程级表。用户不写 GlobalMemory gimbal{16} ，不写 PortBank 。 "
  ],
  [
    "components.html#s1",
    "组件与装配 / Module",
    "Module 封装单位。模板第一参数是 Parent，然后 Trigger 与端口： template <typename Parent, typename Trig, typename... Ports> class Module : public Plugin<Parent, layer::Module, enable_trigger<Module<...>, Trig>, enable_port<Ports...>, enable_memory<Local>, enable_bus<Module<...>, Global>, enable_bus<Module<...>, Local>> {}; Trig 必须是三种触发器之一。跨 Module 的共享量是 GlobalBus<Type, Topic> * 成员；模块内是 LocalBus<Type, Topic> * 。都不继承进业务类型， init() 里 CREATE_GLOBAL_BUS(slot) / CREATE_LOCAL_BUS(slot) 绑死。 Process 也是成员。构造函数里 detect(*this) ，Process 拿到 LocalBus 引用。Process 不声明 Port、不接线。 struct IDetector { virtual DetectionList apply(const ImageFrame & image, const Transform & tf, const FsmState * fsm) = 0; }; struct YoloDetect final : IDetector { DetectionList apply(const ImageFrame & image, const Transform & tf, const FsmState * fsm) override; }; struct DetectWork { LocalBus<FsmState, DetectionState> * fsm = nullptr; IDetector & algo; DetectionList apply(const ImageFrame & image, const Transform & tf) { return algo.apply(image, tf, fsm->get()); } }; struct Detect : Process<DetectorModule> { YoloDetect algo; DetectWork process; explicit Detect(DetectorModule & m); }; struct DetectorModule : Module< Application, InputTrigger<RawImage>, InPort<ImageFrame, RawImage>, OutPort<DetectionList, ArmorObservations>> { GlobalBus<Transform, GimbalPose> * gimbal = nullptr; LocalBus<FsmState, DetectionState> * fsm = nullptr; Detect detect; explicit DetectorModule(Application & app); void init() override; void run() override; }; struct CameraModule : Module< Application, SelfTrigger, OutPort<ImageFrame, RawImage>, OutPort<ImageFrame, RecordImage>> { explicit CameraModule(Application & parent); void run() override; }; struct RecorderModule : Module< Application, InputTrigger<RecordImage>, InPort<ImageFrame, RecordImage>> { explicit RecorderModule(Application & parent); void run() override; }; struct ResetModule : Module<Application, SignalTrigger> { explicit ResetModule(Application & parent); void run() override; }; CREATE_GLOBAL_BUS(slot) / CREATE_LOCAL_BUS(slot) 写在 init() ，按成员类型推导绑到指针，不是字符串哈希。沿 parent() 落到带对应 enable_memory 的组件。 ReadOnly 可默认构造，init 里赋值。 run 无 Port 参数。必须先 app.init() 。 Camera / Recorder / Reset 无 Bus 成员，仍收父 App。信号触发时 notify() 就在 Module 上。 Module 的 run 经 GlobalBus at(t) ，把值传给 Process；Process 从 LocalBus get() / put() ，再调 IDetector 。算法不绑 Bus、不绑 Memory。 Detect(DetectorModule & m) 里把 LocalBus 交给 DetectWork，把 algo 交给 DetectWork。同一 Module 里多个 Process 可各自拿同一份 Local 的引用。 "
  ],
  [
    "components.html#s2",
    "组件与装配 / Process",
    "Process template <typename Parent> class Process : public Plugin<Parent, layer::Process, enable_bus<Process<Parent>, Global>, enable_bus<Process<Parent>, Local>> { explicit Process(Parent & parent); }; 无 Port、无 Trigger、无 enable_thread 、无自己的 Memory 能力。 process.Create*Bus() 经 parent() 走到父组件。算法由业务代码自行管理，不参与 TacT 的组件注册和调度。 "
  ],
  [
    "components.html#s3",
    "组件与装配 / Device",
    "Device template <typename Parent, typename... Ports> class Device : public Plugin<Parent, layer::Device, enable_port<Ports...>, enable_memory<Local>, enable_bus<Device<...>, Global>, enable_bus<Device<...>, Local>> { explicit Device(Parent & parent); }; Port（可空）、Local Memory、两种 Bus。无 Trigger，无 enable_thread 。 spin_once / spin 保持默认空。 init() 里 Create*Bus 与 Module 相同。设备循环里 this->Port::send<Topic>() ，也可写 Bus。覆盖 request_stop 时先 IPlugin::request_stop() ，再停 SDK 并 join。下游用 Module + InputTrigger 换手。见 Axioms.md 、 Layers.md 。 "
  ],
  [
    "components.html#s4",
    "组件与装配 / Initial",
    "Initial template <typename Parent> class Initial : public Plugin<Parent, layer::Initial, enable_bus<Initial<Parent>, Global>> { template <typename Type, typename Topic> GlobalBus<Type, Topic> & init_memory(Type value); }; 无 Port、无 Trigger、无线程。只挂 Application，只在 init() 跑一次。 init_memory 建槽并 put(Timestamp{0}, value) 。 Parameter 是 Module： init() 读 YAML，展平为 ParamTable ，写入 GlobalBus<ParamTable, tact::Topic<\"ParamTopic\">> 。消费者在自己的 init() 里绑 ReadOnly ，再 get(\"a.b\") 得到 const tact::ParameterValue & 并保存； run() 用 std::get<T> 取出具体类型。非 const 的 ParamTable 上， get 返回可写引用，外界可以改这个变量。 set 改已有键并增加代数。YAML 增键不必改 Topic 或结构体声明。 "
  ],
  [
    "components.html#s5",
    "组件与装配 / 契约",
    "契约 限定来源 ：mixin 函数 必须 写 this->来源::函数 。 this->period() / this->send 能找到，但必须标清来自哪条基类： this->Trigger::period() 、 this->Port::get<Topic>() / this->Port::send<Topic>() 。Bus 绑定用 CREATE_GLOBAL_BUS(slot) / CREATE_LOCAL_BUS(slot) （展开为 this->GlobalAccess::bind / this->LocalAccess::bind ），或仍写 this->GlobalAccess::CreateGlobalBus<Type, Topic>() 。类模板里基类嵌套名不可见，先 using typename Base::Port （以及 Trigger / GlobalAccess / LocalAccess）。 端口 ：基类列表 = 跨组件的 In/Out。同一 Topic 恰好一对： check_application 编译期校验，Module / Router / Device 构造时登记到本 App 的 PortBank。Process 无 Port。见 Dataflow。 run ：一拍入口（IPlugin 虚函数）。无 Port 参数。用户代码 必须 写 this->Port::get<Topic>() / this->Port::send<Topic>() 。 InputTrigger<Topic> 听该 InPort，可另有只读 InPort。内部 Process 由父 run 顺序调用。 spin_once 在 Application 上按子表递归，在 Module / Router 上等于 run() ，Device / Process 默认空。 Trigger ： enable_trigger<Module<...>, Trig> 是组件能力。写在 Module<Parent, Trig, Ports...> 里并公开继承。没有 Trigger 成员。 wait / notify / period 必须 写 this->Trigger:: 。见 Trigger.md。 潜在线程 ：自触发 / 输入 / 信号有 idle / busy / shutdown 。框架线程看 enable_thread ，见 Thread.md 。 Application::spin() 只给混了该能力的 Module 开线程；也可用 TaskLoop 。Initial / Router / Device / Process 不开框架线程。 Bus ： init() 里 CREATE_GLOBAL_BUS(slot) / CREATE_LOCAL_BUS(slot) （ bind 按成员类型推导）。仍可写 this->GlobalAccess::CreateGlobalBus 。Process 拿 LocalBus 指针。热路径 gimbal->at(t) 在 Module； fsm->get() 在 Process。带初值只能 Initial:: init_memory 。 Process ：Process 是 Module 内一段过程。算法可由普通 C++ 函数或对象实现。 "
  ],
  [
    "components.html#s6",
    "组件与装配 / 源码位置",
    "源码位置 tact/component/application.hpp tact/component/module.hpp tact/component/process.hpp tact/component/device.hpp tact/component/initial.hpp tact/core/check/check_application.hpp "
  ],
  [
    "lifecycle.html#s0",
    "生命周期与线程 / IPlugin 与 Application",
    "IPlugin 与 Application  必须先 app.init()：串行走整树（含 Process / Initial / Device）。未 init 则 run / spin / spin_once 抛 logic_error。 app.spin_once()：按子表对每个子组件 spin_once()。Module 与 Router 都覆盖为 run()。Device / Initial / Process 用默认空实现；父 Module 不自动递归 Process。 app.spin()：只给直接子组件中 owns_thread() 为真的开线程，跑该组件的 spin()（wait → run，同 TaskLoop）。无 enable_thread 的组件不会被拉起。 Router 要持续工作：由某个带 enable_thread 的 Module 在 run() 里同步调用 router.run()。 Process 要跑：由父 Module::run() 同步调用。 Device 要持续工作：靠自持线程 send；下游用 Module + InputTrigger 换手。 request_stop() 置停、叫醒触发器和所有 Module 端口上的等待、递归子组件，然后 spin() join 框架线程。Device 必须在自己的 request_stop 里停 SDK 并 join 自持线程。  "
  ],
  [
    "lifecycle.html#s1",
    "生命周期与线程 / init 与 spin_once",
    "init 与 spin_once 先初始化，再运行一个同步周期。未完成初始化时，受框架保护的运行入口会抛出 std::logic_error。 app.init(); app.spin_once();  "
  ],
  [
    "lifecycle.html#s2",
    "生命周期与线程 / spin 与 request_stop",
    "spin 与 request_stop spin() 阻塞调用线程。由其他执行流发出停止请求，等待运行线程返回后再销毁应用。独立的设备线程由 Device 负责唤醒并回收。 "
  ],
  [
    "lifecycle.html#s3",
    "生命周期与线程 / TaskLoop",
    "TaskLoop 输入 / 信号用 TaskLoop（对 Module 调继承来的 wait() 再 run()）： // idle → wait → busy/run → idle，直到 request_stop TaskLoop<DetectorModule> loop(detector); loop.start(); loop.request_stop(); loop.join();  "
  ],
  [
    "lifecycle.html#s4",
    "生命周期与线程 / 并发读取与销毁顺序",
    "并发读取与销毁顺序  InPort::handle() 返回独立的共享句柄。需要跨线程传递或跨多次读取保存载荷时，持有该句柄，或持有 GlobalBus::at(t) 返回的句柄。 InPort::get() 和 GlobalBus::latest()/value() 为每个读线程保留一份载荷。其他线程覆盖槽位或淘汰样本不会使本次读取失效。同一线程再次调用同一对象的这些裸指针或引用接口时，上一份保护会被替换。线程退出或对象销毁后不得继续使用返回值。 保护槽按对象分配，首次读取可能分配内存。槽数随并发读者峰值增长，退出线程的槽可复用，旧载荷可能保留到复用或对象销毁。 同一个 Application 接受多个停机请求，只有第一次请求递归调用子组件。等停机调用和 spin() 所在线程都返回，再销毁端口及组件。框架不支持在其他线程仍访问端口时直接销毁端口。  "
  ],
  [
    "lifecycle.html#s5",
    "生命周期与线程 / 结构诊断",
    "结构诊断 struct_info() 返回可读树，struct_symbol() 保留原始类型符号。绘图使用 struct_for_view()。旧入口 info() 已弃用。 "
  ],
  [
    "lifecycle.html#s6",
    "生命周期与线程 / 源码位置",
    "源码位置 tact/core/plugin/iplugin.hpptact/component/application.hpptact/trigger/impl/task_loop.hpp "
  ],
  [
    "ports.html#s0",
    "端口与可靠交付 / Topic 与 IPort",
    "Topic 与 IPort 直连边的设计基类。与 IMemory 不互相继承。热路径 无虚函数：Type / Topic 编译期钉死。 不存历史、不进 GlobalMemory / LocalMemory、不查时间、没有 RingBuffer。也没有 put(t) / at(t)。IPort 本身无槽。槽在现成 OutPort / ResponsePort 上；配对后入端指向同一槽，那条实现边叫 Wire。  Type：线上走的载荷（ImageFrame、DetectionList）。 Topic：这条 1-1 线是谁连谁（RawImage）。不是 GlobalBus / LocalBus 上的 Topic，也不是 ROS 那种可多订的名字。规范写法是 tact::Topic<\"RawImage\">。  using RawImage = tact::Topic<\"RawImage\">; using RecordImage = tact::Topic<\"RecordImage\">; using ArmorObservations = tact::Topic<\"ArmorObservations\">; template <typename Type, typename Topic> class IPort { using Payload = Type; using TopicTag = Topic; }; template <typename Type, typename Topic> class InPort : public IPort<Type, Topic> { const Type * get() const; // 拷句柄，不 ack DataHandle<Type> handle() const; // 转发请 send(handle) }; template <typename Type, typename Topic> class OutPort : public IPort<Type, Topic> { void send(Type && value); // move 进槽，不拷 T void send(DataHandle<Type> handle); // 只共享句柄 [[deprecated]] void send(const Type &); // 拷 T，强制 warning }; template <typename Type, typename Topic> class RequestPort : public IPort<Type, Topic> { const Type * take(); // 拷句柄并 ack }; template <typename Type, typename Topic> class ResponsePort : public IPort<Type, Topic> { void deliver(Type && value); // move 进槽，等到 take void deliver(DataHandle<Type> handle); // 只移交句柄 [[deprecated]] void deliver(const Type &); };  "
  ],
  [
    "ports.html#s1",
    "端口与可靠交付 / get、handle、send 与确认机制",
    "get、handle、send 与确认机制 bind / attach / wait_until / stop_wait 是接线与门铃实现，不是用户 API。用户等输入用 Module 继承来的 wait()。  方法 在谁身上 做什么 get() InPort 读当前句柄，空则尚未到达；不 ack handle() InPort 当前槽的 DataHandle；转发请 send(handle)，不要 send(*get()) send(T&&) / send(DataHandle) OutPort 覆盖写入、generation++、叫醒等待的 In；不拷 T send(const T&) OutPort 拷 T 进槽，并打 deprecated warning take() RequestPort 读当前句柄并确认交付 deliver(T&&) / deliver(DataHandle) ResponsePort 写入后堵住，直到对端 take；不拷 T get<Topic>() / send<Topic>() / handle<Topic>() enable_port 流水线 take<Topic>() / deliver<Topic>() enable_port 可靠交付 input_generation() 带 DriveTopic 的 Module DriveTopic 对应入端的代数 wait() InputTrigger<Topic> 模块 听该 Topic 入端门铃  同一 Topic 必须恰好一对，且两端同种：OutPort 配 InPort，或 ResponsePort 配 RequestPort。T 相同。应用根继承 tact::Application<直接子组件...>。一对多 / 多对一不允许。两个 Application 实例各有一份 PortBank，Topic 互不抢。 用户 无 connect()。Module 构造后把端口登记到本 Application 的 PortBank；两端齐了就把 In 接到唯一 Out 的槽（Wire）。不是进程级扫描。 run 无 Port 参数。get<Topic>() / send<Topic>(value) 来自 enable_port。多个 Out 各写各的 Topic。漏写某一端就是漏线，不隐式扇出。 拷贝不要和「无损失」混为一谈：  对象 规则 类内成员（Port 两端持有的句柄、可复用缓冲） 零拷贝，只移交或共享所有权 临时量（栈上局部对象、当帧算完即丢的中间值） 只应 std::move 进 send(T&&)；move 进槽一次后只交 DataHandle 转发 / 一对多 send(handle)；DataFanout / DataSelector 共享同一句柄，不拷 T 左值 send(x) / send(*ptr) 仍能编译，但会拷 T，并强制 deprecated warning  无损失指的是 Wire：没有记忆、没有查时间、没有换成另一份数据。热路径 send(std::move(x)) 或 send(handle) 不拷 T。 "
  ],
  [
    "ports.html#s2",
    "端口与可靠交付 / Module 继承端口",
    "Module 继承端口 Module 经 enable_port<Ports...> 公开继承 端口列表，不是成员里再放一层包装，也不是 Port 的子类反过来当 Module。 template <typename Parent, typename Trig, typename... Ports> class Module : public Plugin<Parent, layer::Module, enable_trigger<Module<...>, Trig>, enable_port<Ports...>, enable_memory<Local>, enable_bus<Module<...>, Global>, enable_bus<Module<...>, Local>> {};  跨 Module 的端口只出现在这个基类列表和 enable_port 的 get / send 上。Process 没有 Port。Trigger 是模板参数。Create*Bus 是 enable_bus 的成员。装配见 Encapsulation.md。 "
  ],
  [
    "ports.html#s3",
    "端口与可靠交付 / run",
    "run run 是 Module 的入口。Trigger 等到条件满足后调用它。  参数：无。继承端口上的 this->Port::get<Topic>() / this->Port::send<Topic>() 来自 enable_port。没有 InPort = 自触发源。用户 run() 必须写 this->Port::，不要只写 this->get / this->send。 返回值：void。用 this->Port::send<Topic> 显式发送。可发多个 Out，各写各的 Topic。漏写某一端就是漏线，不隐式扇出。  struct CameraModule : Module< Application, SelfTrigger, OutPort<ImageFrame, RawImage>, OutPort<ImageFrame, RecordImage>> { void run() override; }; struct RecorderModule : Module<Application, InputTrigger<RecordImage>, InPort<ImageFrame, RecordImage>> { void run() override; };  "
  ],
  [
    "ports.html#s4",
    "端口与可靠交付 / 接线（Wire）",
    "接线（Wire） 用户不写 connect()，也不声明 Wire。Application 持有全部带 Port 的子组件，并打开 enable_wire（本实例一份 PortBank）。check_application<带 PortsTuple 的组件...>() 编译期从类型列表收齐端口、校验 Topic 1-1 且 Type 相同；Application 自动核对实际组件。 运行时：Module / Router / Device 构造在 parent_ 就绪后把 In/Out 登记到该 Application 的 PortBank。两端齐了就接上。根在 Application，不是进程级静态表。Port 不走构造参数。裸 InPort/OutPort（不经 Module / Router / Device）不接线。 一对多 / 多对一不能在 Wire 层做（破坏 1-1）。现成 Router：DataFanout 对所有（或 mask 选中的）Out send 同一句柄（共享一份 T）；DataSelector 按控制口 index 取一路 handle 再 send 到 Out。控制线小结构体仍走 send(T&&)。控制线也是普通 1-1 Port。Router 不占线程，见 Thread.md。 "
  ],
  [
    "ports.html#s5",
    "端口与可靠交付 / RequestPort::take 与 ResponsePort::deliver",
    "RequestPort::take 与 ResponsePort::deliver take() 在未配对或尚未收到载荷时返回空指针。成功取出时立即确认，确认不代表业务处理已经完成。deliver() 等待对端确认或停止信号。请让收发端在可以独立推进的执行流上运行，避免单线程在发送时阻塞，无法执行接收步骤。 "
  ],
  [
    "ports.html#s6",
    "端口与可靠交付 / Server",
    "Server Server<Parent, Request, ReqTopic, Response, RespTopic> 在请求到达时调用 take。没有请求时直接返回，否则调用下列虚函数，并通过 deliver 交付结果。请求和回复各占一条独立的 Wire。 virtual Response serve(const Request & req) = 0;  "
  ],
  [
    "ports.html#s7",
    "端口与可靠交付 / 源码位置",
    "源码位置 tact/port/in_port.hpptact/port/out_port.hpptact/port/request_port.hpptact/port/response_port.hpptact/component/server.hpp "
  ],
  [
    "router.html#s0",
    "路由与分支 / Router",
    "Router 端口合并 / 分发。有 Port，无 Trigger、无 Bus、无框架线程。 现成实现： DataFanout 、 DataSelector 。 A5：一对多 / 多对一在 Router 内部 get 再 send ，不把一条 Wire 接到多个 In。 spin_once() = run() 。 app.spin() 仍跳过它（无 enable_thread ）。 持续跑必须由某条 已经存在 的执行流同步调用（通常是某个 Module 的 run() ）。 选它：运行期切 mask / index 的分发与合并。需要读 Bus 再决定出口的，用 Module，不要硬塞成 Router。 "
  ],
  [
    "router.html#s1",
    "路由与分支 / DataFanout",
    "DataFanout DataFanout<Parent, Type, InTopic, CtrlTopic, OutTopics...> 从一个输入获取共享句柄。 FanoutControl::mask 的第 i 位对应输出列表中从零开始的第 i 路。每路使用独立 Topic。没有控制值时选中全部输出；没有输入数据时直接返回。 "
  ],
  [
    "router.html#s2",
    "路由与分支 / DataSelector",
    "DataSelector DataSelector<Parent, Type, OutTopic, CtrlTopic, InTopics...> 使用 SelectorControl::index 选择输入。没有控制值时选第 0 路。索引越界或所选输入没有数据时，本拍不发送。 "
  ],
  [
    "router.html#s3",
    "路由与分支 / 示例 · 第 26 课",
    "示例 · 第 26 课 模式切换教程 using Split = tact::DataFanout<Host, int, tact::Topic<\"RawFrame\">, tact::Topic<\"FrameRouteMask\">, tact::Topic<\"AimFrame\">, tact::Topic<\"BuffFrame\">>; 写入控制值和图像后，在当前执行流调用路由器。控制端口本身不会为路由器创建执行线程。 "
  ],
  [
    "router.html#s4",
    "路由与分支 / 源码位置",
    "源码位置 tact/component/router.hpp tact/component/data_fanout.hpp tact/component/data_selector.hpp "
  ],
  [
    "memory.html#s0",
    "总线与存储 / GlobalBus",
    "GlobalBus 在初始化阶段绑定总线。跨模块读取历史样本时使用与写入端一致的时间戳。 template <typename Type, typename Topic> class GlobalBus : public IMemory<Type, Topic> { void put(Timestamp t, DataHandle<Type> h); std::optional<DataHandle<Type>> at(Timestamp t) const; };  调用仍是 gimbal.at(t)。有 GlobalBus 的组件里不写 GlobalMemory 类型。槽不在访问口上，在 GlobalMemory 里。 "
  ],
  [
    "memory.html#s1",
    "总线与存储 / latest 与 value",
    "latest 与 value const Type* latest() const 在没有样本时返回空指针。const Type& value() const 在相同条件下抛出 std::logic_error。若需要跨线程保留数据，请持有 at(t) 返回的句柄。 "
  ],
  [
    "memory.html#s2",
    "总线与存储 / IMemory",
    "IMemory 存储设计基类。与 IPort 不互相继承。热路径 无虚函数。用户在 Module 上不写 IMemory。 template <typename Type, typename Topic> class IMemory { // 设计基类。Buffer 在 GlobalMemory / LocalMemory 里 }; using GimbalPose = tact::Topic<\"GimbalPose\">; // GlobalBus：坐标系 using ChassisState = tact::Topic<\"ChassisState\">; // GlobalBus：底盘状态 using DetectionState = tact::Topic<\"DetectionState\">; // LocalBus：检测状态机  Topic 是编译期类型。推荐直接写 tact::Topic<\"Name\">，不必再为每个 Topic 建空结构体。同一种 Type、两份存储，必须是两个 Topic、两个实例。热路径不按字符串查找。 "
  ],
  [
    "memory.html#s3",
    "总线与存储 / GlobalMemory",
    "GlobalMemory template <typename Type, typename Topic> class GlobalMemory : public GlobalBus<Type, Topic> { explicit GlobalMemory(std::size_t capacity); };  进程内共享。每一份实例：自己的时间表 Buffer + 一把短锁。内部可用 Channel / RingBuffer，用户 API 不出现 Channel。容量 1 = 只留最新。put / at 就是 GlobalBus 上的方法，没有第二份对象。用户不写这个类型。  方法 做什么 构造 capacity 分配这一份时间表（Bank 第一次申请时） put(t, value) / put(t, h) 写入。t 必须非递减，否则拒绝、不写环 at(t) 精确匹配 t。没有相等样本返回空（查时间损失）  邻近 / 夹逼不在本期。锁在 put / at 内，拷完句柄再释放。谁 put 由带该 GlobalBus 的组件负责。 gimbal.put(t, pose); auto tf = gimbal.at(t); // 可能空  "
  ],
  [
    "memory.html#s4",
    "总线与存储 / LocalBus 与 LocalMemory",
    "LocalBus 与 LocalMemory Local 也是 Bus。访问口是 LocalBus；槽在 LocalMemory 里，二者同一对象。 template <typename Type, typename Topic> class LocalBus : public IMemory<Type, Topic> { void put(Type value); // 常用：直接写值 void put(DataHandle<Type> h); // 空句柄清空；已有句柄零拷贝 const Type * get() const; }; template <typename Type, typename Topic> class LocalMemory : public LocalBus<Type, Topic> {};  本 Module 线程内。每一份实例一个当前槽。无历史、无时间戳、无锁。第一次 CreateLocalBus 即就绪。Process 调 get() / put()，不拥有这份存储。  方法 做什么 put(value) 覆盖当前槽 put(h) 覆盖当前句柄；空句柄清空 get() 读当前值指针；未 put 过为空 value() 读 const Type &；未 put 过抛异常 get_or(x) 有值则拷贝，否则返回 x  fsm.put(next); const FsmState *s = fsm.get();  "
  ],
  [
    "memory.html#s5",
    "总线与存储 / Bus 权限句柄",
    "Bus 权限句柄 GlobalBus<Type, Topic> * 默认可读可写。需要收窄权限时，用它的三个嵌套句柄类型（LocalBus 同样有）：句柄可默认构造，在 init() 里赋值。  句柄 能做什么 拷贝 GlobalBus<T, Topic>::ReadOnly at(t)、latest()、value() 可拷贝 GlobalBus<T, Topic>::WriteOnly put(t, ...) 只能移动 GlobalBus<T, Topic>::ReadWrite 读写 只能移动  auto & bus = this->GlobalAccess::CreateGlobalBus<Pose, tact::Topic<\"GimbalPose\">>(); PoseBus::WriteOnly writer(bus); // 只写 PoseBus::ReadOnly reader(bus); // 只读 PoseBus::ReadOnly down = rw; // ReadWrite 可降级成 ReadOnly void consume(PoseBus::ReadOnly r); // 形参收 ReadOnly，传完整 bus 也行  权限只能降不能升：ReadWrite → ReadOnly，反过来不行；const GlobalBus & 只能得到 ReadOnly。句柄就是一个指针，没有额外开销。这是编译期类型约束，不是安全边界，拿着完整 bus 引用的人仍可写。CreateGlobalBus / CreateLocalBus 不变。 "
  ],
  [
    "memory.html#s6",
    "总线与存储 / 并发读取与销毁顺序",
    "并发读取与销毁顺序  InPort::handle() 返回独立的共享句柄。需要跨线程传递或跨多次读取保存载荷时，持有该句柄，或持有 GlobalBus::at(t) 返回的句柄。 InPort::get() 和 GlobalBus::latest()/value() 为每个读线程保留一份载荷。其他线程覆盖槽位或淘汰样本不会使本次读取失效。同一线程再次调用同一对象的这些裸指针或引用接口时，上一份保护会被替换。线程退出或对象销毁后不得继续使用返回值。 保护槽按对象分配，首次读取可能分配内存。槽数随并发读者峰值增长，退出线程的槽可复用，旧载荷可能保留到复用或对象销毁。  "
  ],
  [
    "memory.html#s7",
    "总线与存储 / 源码位置",
    "源码位置 tact/core/memory/bus.hpptact/core/memory/local_bus.hpptact/memory/memory.hpp "
  ],
  [
    "triggers.html#s0",
    "触发器 / ITrigger",
    "ITrigger 以下声明只展示调用关系，完整定义见本页源码链接。 class ITrigger { void wait(); // Self：空操作 void request_stop(); // 置 stop，派生类可叫醒 wait }; class SelfTrigger : public ITrigger {}; template <intmax_t Count, typename Period = std::milli> class Timer : public SelfTrigger { // Timer<2> = 2ms；也可 Timer<2, milliseconds> static constexpr duration period(); // 用户 run() 必须写 this->Trigger::period() void wait(); void request_stop(); }; template <typename Topic> class InputTrigger : public ITrigger { // tact/trigger；DriveTopic = Topic using DriveTopic = Topic; }; class SignalTrigger : public ITrigger { void wait(); // 阻塞到 notify 或 request_stop void notify(); // 可跨线程 void request_stop(); };  "
  ],
  [
    "triggers.html#s1",
    "触发器 / 自触发器",
    "自触发器 SelfTrigger Module 仍有框架线程，wait 为空。合法用法：run() 里阻塞 IO（ioctl、串口读），由 spin() 开的那条线程卡住。外界不能靠 Trigger 叫醒它；停机走 shutdown。 SDK / 回调自带线程的源头写成 Device：无 Trigger，内部线程 send，下游 Module 用 InputTrigger 换手。见 Axioms.md。 "
  ],
  [
    "triggers.html#s2",
    "触发器 / 计时器 Timer",
    "计时器 Timer Timer 公开继承 SelfTrigger，再经 enable_trigger 混进 Module。没有单独的 Timer 成员。spin() 调的是继承来的 wait()；用户 run() 里不要再 sleep。 规范（必须）： mixin 上来的函数必须用 this->来源::函数 标清来源。this->period() 能编过，但看不出是 Trigger 的 API。不要省略限定，不要再放 Timer / Port 成员。类模板里先 using typename Base::Trigger / using typename Base::Port。  来源 写法 Trigger（含 Timer） this->Trigger::period() / this->Trigger::wait() / this->Trigger::notify() Port this->Port::get<Topic>() / this->Port::send<Topic>() GlobalBus CREATE_GLOBAL_BUS(slot) / this->GlobalAccess::CreateGlobalBus<Type, Topic>() LocalBus CREATE_LOCAL_BUS(slot) / this->LocalAccess::CreateLocalBus<Type, Topic>()  void GenerateModule::run() { const float dt = std::chrono::duration<float>(this->Trigger::period()).count(); this->Port::send<SineSample>(sample); }  完整契约见 组件与装配。 "
  ],
  [
    "triggers.html#s3",
    "触发器 / 输入触发",
    "输入触发 现成实现：InputTrigger<Topic>（tact/trigger/input_trigger.hpp）。core 看到 DriveTopic 后，wait 转到 wait_for_input<Topic>()，只听该 InPort 的 generation（不是等齐所有 InPort）。可以另有只 get 的 InPort。run 无 Port 参数。其它依赖经 GlobalBus 或 LocalBus。线程 idle 时对 Module wait()；DriveTopic 更新 → 立刻 busy / run。内核循环用 TaskLoop。 "
  ],
  [
    "triggers.html#s4",
    "触发器 / 信号触发",
    "信号触发 自定义何时触发。等待的 Module 公开继承 SignalTrigger（经 enable_trigger），notify() 就在 Module 上。 外界必须持有该 Module 引用：foo.notify()。没有引用就唤不醒。不按名字广播。notify 不带载荷；状态经 GlobalBus 或 LocalBus。可从其它线程调用（唤醒 idle 上的 wait）。同一边沿要叫醒多个 Module：调用方挨个 notify()。Reset 无 Bus 成员，仍收父 App。 struct ResetModule : Module<Application, SignalTrigger> { explicit ResetModule(Application & parent); void run() override; }; struct Application : tact::Application<> { ResetModule reset; Application(); void on_key() { reset.notify(); } };  "
  ],
  [
    "triggers.html#s5",
    "触发器 / 源码位置",
    "源码位置 tact/trigger/timer.hpptact/trigger/input_trigger.hpptact/core/plugin/enable_trigger.hpp "
  ],
  [
    "parameters.html#s0",
    "参数与在线更新 / Parameter",
    "Parameter tact::Parameter<App> 是唯一的参数 Module：启动时读 YAML，展平成 ParamTable ，写入唯一一条 GlobalBus<ParamTable, Topic<\"ParamTopic\">> 。其他 Module 只拿只读句柄，按点号键取引用。YAML 增删键不必改 Topic 或结构体声明。YAML 用 CMake\n            目标 tact::yaml （ TACT_WITH_YAML=ON ，默认开）。框架本体不依赖 yaml-cpp，关掉后没有 Parameter 和 lesson_12_parameter、lesson_13_configuration 。 "
  ],
  [
    "parameters.html#s1",
    "参数与在线更新 / ParamTable 与 ParameterValue",
    "ParamTable 与 ParameterValue 每拍读取一次当前参数表。使用 get 返回的引用时保留对应快照的有效期。在线更新后，需要重新读取总线才能获得新值。 const ParamTable & params = parameter_. value (); const tact::ParameterValue & amplitude = params. get ( \"source.amplitude\" ); double a = std:: get < double >(amplitude);\n\nParamTable local = params; // 需要改时先拿到非 const 表 local. get ( \"source.amplitude\" ) = 2.0 ;\nlocal. set ( \"source.amplitude\" , 2.0 ); // 改已有键，类型必须与建表时相同，并增加 generation Parameter 是 Module， Timer<50> ，建议声明在消费者之前，init 先填后绑。 调用端是 GlobalBus<ParamTable, Topic<\"ParamTopic\">>::ReadOnly 。 value() 返回当前表，再 get(\"a.b\") 。 键缺失时 get 抛 std::runtime_error 。 ParameterValue 是 variant<bool, int, double, string, vector<double>> ，读出具体类型用 std::get<T> 。 只读句柄上的 get 返回 const ParameterValue & 。非 const 的 ParamTable 上， get 返回可写引用，外界可以改这个变量。 运行期改值由 Parameter 写回总线。 改 YAML 不重编已有读取代码；只有真正使用新键的 Module 才加一行 get 。 嵌套 map 展成点号键，如 ekf.outpost.radius 。序列保持为一个键上的 vector<double> 。角度按 YAML 原单位存放。 "
  ],
  [
    "parameters.html#s2",
    "参数与在线更新 / ParamTable::set",
    "ParamTable::set void set(const std::string& key, ParameterValue value) 只能更新已有键。键不存在或值类型发生变化时抛出 std::runtime_error 。成功写入后 generation() 增加一次。直接修改可写引用不会增加计数。可用 contains(key) 预先检查键是否存在。 "
  ],
  [
    "parameters.html#s3",
    "参数与在线更新 / Parameter::set",
    "Parameter::set 第 22 课 · 运行期调参 业务在 run() 里调用 Parameter::set(key, value) 改已有键并发布新快照。框架不绑定调试宿主。运行期只有持有 Parameter 的组件写这条参数总线。 "
  ],
  [
    "parameters.html#s4",
    "参数与在线更新 / 源码位置",
    "源码位置 tact/component/parameter.hpp tact/component/param_table.hpp "
  ],
  [
    "view-tools.html#s0",
    "StructView 与绘图工具 / 导出与绘图",
    "导出与绘图 在 app.init() 完成后调用 std::string IPlugin::struct_for_view() const ，此时初始化阶段登记的 Bus 已可见。要取得完整拓扑，从 Application 调用该方法，将返回的 JSON 字符串保存为 view.json 。 在仓库根目录执行以下命令。第一条输出 DOT 文本，第二条生成 SVG 文件。 python3 tact/tools/view_struct.py view.json python3 tact/tools/view_struct.py view.json --format svg -o view.svg 参数 取值与默认行为 json_file 必填文件路径，传 - 从标准输入读取 --format 默认 dot 。可选 svg 、 png 、 pdf ，这三种格式需要 Graphviz 的 dot 命令 -o / --output DOT 默认写到标准输出。其他格式必须指定输出路径 --rankdir 默认 LR （从左向右），可选 TB （从上到下） "
  ],
  [
    "view-tools.html#s1",
    "StructView 与绘图工具 / Python 接口",
    "Python 接口 调用 返回值与用途 extract_json(text) 从文本中解析第一个 JSON 对象，允许前面带有结构说明 load_view(source) 从路径或标准输入标记 - 读取，返回根节点字典 to_dot(root, rankdir=\"LR\") 将根节点转换为 DOT 字符串，无需安装 Graphviz "
  ],
  [
    "view-tools.html#s2",
    "StructView 与绘图工具 / JSON 节点",
    "JSON 节点 根节点和子节点共用下表。沿 children 递归建立节点索引，再用根节点的 links 解析跨节点关系。 字段 类型 含义 id 字符串 本次导出中的节点标识，保留完整路径 layer 字符串 Application、Module、Process、Initial、Router 或 Device role 可选字符串 专用绘图角色。Module 可为 Parameter 或 Server，Router 可为 DataFanout 或 DataSelector。Process 按层级显示。该字段不改变调度与接线。旧 JSON 仅能从框架类型全名恢复角色；业务派生类需重新导出。未知角色按原层级绘制。 name / symbol 字符串 类型显示名与原始类型符号。成员变量名不在这两个字段中 capabilities / trigger 字符串数组 / 字符串 已启用的能力与触发器名称 ports 对象数组 每项含方向 dir （ in 或 out ）、 topic 、 symbol buses / memories 对象数组 分别记录本节点访问的总线和持有的存储。每项含 scope 、 type 、 topic 、 symbol children 节点数组 直接子组件，空数组表示叶节点 "
  ],
  [
    "view-tools.html#s3",
    "StructView 与绘图工具 / 根节点连接表",
    "根节点连接表 以下为 links 数组的示意片段，省略了对应的节点树。 [ {\"kind\": \"port\", \"topic\": \"Frame\", \"from\": \"0.1\", \"to\": \"0.2\"}, {\"kind\": \"bus\", \"scope\": \"global\", \"type\": \"Pose\", \"topic\": \"GimbalPose\", \"host\": \"0\", \"clients\": [\"0.2\"]} ] Port 的 from 和 to 分别引用发送和接收节点。每项对应一条 Wire。当前字段没有单独的可靠交付或路由控制标记。细分时需额外的端口声明或明确映射，不能从 Topic 子串推断。 Bus 的 host 引用存储宿主， clients 列出访问节点。示例只能确定节点 0.2 访问了该存储，无法据此判断读写方向。 绘图时将 Process 的 GlobalBus 访问合并到所属 Module，同一槽位只接一次。Initial 和 Parameter 的 buses 项带有 writes: true 时，橙色箭头指向对应的 GlobalBus 槽位。LocalBus 仅在所属 Module 内列出槽位，不画接线。 存储匹配 先按 host 找到宿主，再在其 memories 中匹配 scope （ global 或 local ）、 topic 和 type 。匹配使用完整字符串，显示时才缩写。若无法唯一定位，按设计规范标记为待定位。 "
  ],
  [
    "view-tools.html#s4",
    "StructView 与绘图工具 / 源码位置",
    "源码位置 tact/core/plugin/iplugin.hpp tact/tools/view_struct.py "
  ],
  [
    "symbols.html#s0",
    "类型与能力索引 / 类型与职责",
    "类型与职责 类型 角色 Application 应用根节点，持有接线表和全局存储。 Initial 初始化共享状态。 Topic 编译期标签。规范写法 tact::Topic<\"Name\"> 。Port 上表示谁连谁；GlobalBus / LocalBus 上表示哪一份存储。两套不要混用。 IPlugin 组件基类。用户虚函数： init （一次性）、 run （一拍）、 spin_once / spin （生命周期）、 request_stop 。 init_tree 非虚，链顶 Application::init() 调用。诊断： struct_info （可读）、 struct_symbol （mangled）、 struct_for_view （可视化 JSON）。 info 已弃用。子表、层级标签、端口收集不是 public。Port/Memory/Trigger 热路径仍无虚函数。 Highest 链顶哨兵。不是组件，没有实例。Application 的 ParentType。 Plugin Plugin<Parent, Layer, Mixins...> 。聚合 IPlugin 与各 enable_*。 parent() / highest() 。 enable_memory enable_memory<Global> → memory<Type, Topic>() ； enable_memory<Local> → local<Type, Topic>() 。 enable_bus CreateGlobalBus / CreateLocalBus 成员。沿 parent() 追溯到对应 Memory。 enable_wire Application 的接线能力。持有本实例 PortBank。不是第四层组件。 PortBank 按 Topic 登记唯一 Out / In。用户不写这个类型。两个 Application 各有一份。 Module Module<Parent, Trig, Ports...> 。以无参 run 为契约。构造时把端口登记到 highest() 的 PortBank。 IPort 直连概念。只有 Type / Topic。无锁、无槽。现成实现在 tact/port/ 。 Port 流水线 InPort / OutPort （ send / get ，覆盖最新）；可靠 RequestPort / ResponsePort （ take / deliver ，槽深 1）。同一 Topic 两端必须同种。 Server 现成 Module。 RequestPort 收请求， serve 后 ResponsePort deliver 回复。与 Parameter 不同（请求-应答 vs 参数表）。 Parameter 现成 Module。启动时把 YAML 展平为 ParamTable 写入唯一一条 GlobalBus<ParamTable, Topic<\"ParamTopic\">> 。 get(key) 返回该键上变量的引用；运行期可按键改已有值。 Router 现成组件基类， layer::Router 。有 Port，无 Trigger、无线程。 DataFanout 分发， DataSelector 合并。 Device 现成组件基类， layer::Device 。Port（可空）+ Local Memory + 两种 Bus。无 Trigger、无 enable_thread 。框架不开线程。 Wire Port 按 Topic 配对后的实现边。用户 API 看不见，也不声明 Wire<Id> 。根在 Application 的 PortBank，不是进程级表。 check_application 编译期从带 PortsTuple 的组件（Module / Router / Device）收齐端口，校验 Topic 1-1 且 Type 相同。由 Application 自动执行 。 run 一拍计算。IPlugin 虚函数，默认空；用户 Module::run() 覆盖。无 Port 参数。不要叫 main。 init / init_tree 一次性准备。 init() 虚、默认空。 init_tree() 先本节点再子树；链顶 Application::init() 走完后才允许 run / spin。 spin_once Application：按登记顺序对每个子组件调 spin_once 。Module / Router：只调 run() ，不自动跑 Process。Device / Initial / Process：默认空。未 init 抛 logic_error 。 spin Application：给混了 enable_thread 的直接子组件各开一条线程跑 spin() ，阻塞到 request_stop 。Module： wait → run 循环（同 TaskLoop）。Initial / Router / Device / Process 不占框架线程。见 Thread.md 。 struct_info 多行字符串：App/Module/Process 树 + 链顶 Port 数据流。类型名 demangle，方便人读。 struct_symbol 同结构，类型名用 typeid().name() 原串（如 N9port_line14GenerateModuleE ）。 struct_for_view JSON：节点 id / layer / name / symbol / capabilities / trigger / ports / buses / memories / children 。链顶 links ： kind=port 为 1-1 实线， kind=bus 为 host 与 clients。消费方 tact/tools/view_struct.py 。编译时写到 build/struct/ 。 info 已弃用，等价 struct_info 。 ITrigger 触发设计基类。热路径无虚函数。 wait / request_stop 在组件上。 enable_trigger enable_trigger<Derived, Trig> 。Trig 带 DriveTopic 时 wait 转到 wait_for_input<DriveTopic> 。 TaskLoop Input / Signal 的内核循环： wait → run ，直到 request_stop 。SelfTrigger 不要用。 SelfTrigger 自触发。框架不管 wait；相机/串口自己循环。 Timer Timer<Count, Period=milli> ，SelfTrigger 派生。 Period 可以是 ratio 或 chrono duration。 Timer<2> / Timer<2, milliseconds> 为 2ms， Timer<1, ratio<1>> / Timer<1, seconds> 为 1s。用户 run() 必须写 this->Trigger::period() 。 InputTrigger 预设。 InputTrigger<Topic> ， DriveTopic = Topic 。 wait 听该入端（ InPort 或 RequestPort ）的 generation。 SignalTrigger 信号触发。Module 公开 notify() ； wait 可跨线程被叫醒。 IMemory 存储设计基类。热路径无虚函数。不是用户写的成员类型。 GlobalBus GlobalBus<Type, Topic> * 。跨模块访问口。与对应 GlobalMemory 是同一对象。 put(t,h) / at(t) 。 LocalBus LocalBus<Type, Topic> * 。模块内访问口。与对应 LocalMemory 是同一对象。 put(h) / get() 。 GlobalMemory GlobalMemory<Type, Topic> 。Bank 懒创建。继承 GlobalBus。用户不写这个类型。 LocalMemory LocalMemory<Type, Topic> 。Bank 懒创建。继承 LocalBus。用户不写这个类型。 Channel 某一份 GlobalMemory 内部的时间表，不是用户 API，也不是 Port。 DataHandle 类内成员与存储共享量用的只读句柄。零拷贝指 move 进槽或共享 shared_ptr ，不拷 T 。 Process Process<Parent> 。无 Port、无 Trigger、无线程。 parent() 追溯。由父 Module run() 同步调用。 "
  ],
  [
    "symbols.html#s1",
    "类型与能力索引 / 源码位置",
    "源码位置 tact/tact.hpp "
  ],
  [
    "components.html#system",
    "Application 自动装配与统一检查",
    "componentArgs ManualApplication tact::Application<Camera, Fusion, Imu> Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。"
  ],
  [
    "README.html",
    "快速开始",
    "用 tact::Application 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。 Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： Application → Module | Device | Router | Initial ； Process 只挂 Module，与 Module 不平级。 数据走三条路： 路 用户写的类型 用途 直连 InPort / OutPort Module 之间 1-1 传当前帧。同一 Topic 恰好一对，无记忆 跨 Module 存储 GlobalBus<Type, Topic> * 坐标系、底盘等。带时间戳， at(t) 精确匹配 模块内存储 LocalBus<Type, Topic> * 状态机等。只保留当前值 从 第 01 课 开始，先跑通一帧，再按需选择 数据通信 、 触发机制 和 线程管理 。本地直接打开 docs/api/index.html 可离线浏览和搜索全部文档。 设计约束见 docs/Axioms.md 、 docs/Layers.md 、 docs/Architecture.md 、 docs/Dataflow.md 、 docs/Trigger.md 、 docs/Encapsulation.md 、 docs/Thread.md 。使用 TacT 的业务工程按 docs/ProjectLayers.md 分成 Methods / Modules / Application。 依赖 CMake 3.16 或更高 C++20 编译器 线程库 配置时能访问 GitHub（FetchContent 拉取 GoogleTest 1.14.0，只给测试用） 可选：yaml-cpp（ TACT_WITH_YAML ，系统没有则 FetchContent 0.8.0） 构建与测试 本仓库是独立 CMake 工程 tact ，不是给别的工程 add_subdirectory 的子模块。 示例每秒打印一次，从 ticks=1 增至 ticks=10，约 10 秒后以 0 退出。编译示例时把结构图写到 build/struct/ （Port 实线，GlobalBus 绑定用虚线，初始化写入用橙色箭头；本机有 Graphviz 则同时写出 PNG 和 PDF，否则只写 DOT）。CMake configure 不导出图片。关掉： -DTACT_VIEW_STRUCT=OFF 。 可选开关： 选项 默认 作用 TACT_BUILD_EXAMPLES ON 教程与系统示例程序 TACT_BUILD_TESTS ON GoogleTest 与契约编译失败用例 TACT_VIEW_STRUCT ON 编译时写出 build/struct/*.png 与 *.pdf TACT_WITH_YAML ON 预设 Parameter ，需要 yaml-cpp（ tact::yaml ） TACT_DIAGNOSTICS DEBUG 可选告警策略 ，支持 OFF、DEBUG、STRICT TACT_RUNTIME_STATS OFF 普通端口版本统计 TACT_SANITIZER 空 GCC / Clang 可选 address （ASan）或 thread （TSan） 用独立构建目录运行并发压力测试。启用消毒器后，CTest 按测试程序分组，普通构建仍逐用例登记。 契约用例在 ctest 里跑，不在配置阶段 try_compile 。CLion 打开本目录即可。 目录 项目教程 项目教程 是唯一教程入口：12 节主课、选修实验、阶段快照，以及五个系统示例。建议先运行 第一次运行 ，再学习 两个模块如何连线 。有经验的用户可直接查看 系统示例 。模拟采集无需相机、串口或 GPU。 只学入门课时，在仓库根目录执行以下命令。关闭测试和 YAML 后无需下载 GoogleTest 或 yaml-cpp。 首轮输出包含 sample=7 。普通课程的 application.hpp 声明组件与接线， main.cpp 调用 init() 和 spin() 。开启测试并完整构建后，可以执行 ctest --test-dir build -L tutorial --output-on-failure 。第 02、05 课的错误程序只在独立的诊断测试中编译。 参数配置 实验 B 与 裁判地面站 演示 YAML 与运行期更新，需要 TACT_WITH_YAML=ON 。运行期改值由业务工程调用 Parameter::set ，框架不绑定调试宿主。"
  ],
  [
    "README.html#s0",
    "快速开始 / 依赖",
    "用 tact::Application 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。 Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： "
  ],
  [
    "README.html#s1",
    "快速开始 / 构建与测试",
    "用 tact::Application 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。 Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： "
  ],
  [
    "README.html#s2",
    "快速开始 / 目录",
    "用 tact::Application 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。 Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： "
  ],
  [
    "README.html#s3",
    "快速开始 / 项目教程",
    "用 tact::Application 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。 Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： "
  ],
  [
    "README.html#s4",
    "快速开始 / 参数配置",
    "用 tact::Application 声明完整装配。Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。 Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： "
  ],
  [
    "Changelog.html",
    "版本日志",
    ""
  ],
  [
    "Guideline.html",
    "系统设计手册",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，不能据此断言硬件已执行 多久以后结果失效？ 由业务给出最大允许帧龄 在输出端复核帧龄，另外规定断流时的超时行为 给延迟留出可测量的预算。 假设某项目要求从采集到记录的 P95 帧龄不超过 20 ms，可以先分配采集与交接 3 ms、检测 10 ms、解算与规划 3 ms、输出 2 ms，剩余 2 ms 吸收抖动。这些数字仅作演算。验收时按帧号配对采集与输出时间，计算每帧差值，再取整体 P95。各阶段的 P95 相加不能代替端到端测量。另报跳帧率，避免遗漏被丢弃的慢帧。 2. 先画一条能运行的链 下面是示例的逻辑视图。横向箭头是独立的 Port 连接，竖线表示访问同一份全局存储。方括号内的两个过程由 Detector 同步调用。 跟随第 42 帧走一遍，检查每一步由谁推进。 Camera 先以 42 为键写入姿态，再发送第 42 帧。颠倒顺序会让下游有机会先读到图像。 Detector 跳过空输入和重复帧，把观测及帧号传给 Solver。即使观测无效，仍会生成本帧结果。 Solver 用 42 查询姿态。 Aimer 生成结果并保留帧号。两步之间通过函数参数传值。 UartSink 读取最新结果。若它落后，记录中可能直接从 41 跳到 43。需要逐条确认的业务应重新选择交付方式。 示例把帧号当成时间键，便于构造精确匹配。真实相机和姿态传感器若各有时钟，需要先确定时钟换算、时间单位和容许误差。默认的精确查询不会自动寻找最近样本。 3. 按等待条件划分组件 把“谁需要独立等待”写在每个方框旁。第 28 课由 spin() 启动三个模块线程。Replay 每 250 毫秒调用 Camera 回放，Detector 等待 RawFrame，UartSink 等待 AimCommand。Solver 和 Aimer 只消费同一次计算的上一步结果，拆成独立模块会增加两次交接，还要决定中间结果能否被覆盖。 遇到的需求 从哪种设计开始 何时重新考虑 固定节拍取样 Module 配 Timer SDK 已经持有回调线程时改用 Device 新帧到达后处理 Module 配 InputTrigger 多个输入时指定唯一驱动源，其他输入明确时间对齐规则 同一帧内继续计算 普通函数，或由 Module 同步调用的 Process 需要独立频率、阻塞等待或隔离慢消费者时再拆 Module 等待外部重置 Module 配 SignalTrigger 通知不带数据，需要传值时单独设计数据通道 只在启动时提供共享初值 Initial 运行时还要改值时，指定持续负责写入的组件 按已有控制量分发或选择 Router 决策依赖共享状态时，交给 Module 计算控制量 Application 负责组合、初始化和停止组件。数值算法留在 Methods 层，用业务类型定义输入输出。Module 负责连接框架与算法。具体目录建议见 业务工程分层 ，各组件能力见 组件选型 。 4. 给每条连接写清约定 先填表，再声明端口。表里写不清的地方，通常就是联调时会遇到的歧义。 名称与载荷 写入方 → 读取方 触发与保留方式 缺失或积压时 RawFrame · Frame Camera → Detector 新帧唤醒 Detector，普通 Port 保留最新帧 空输入跳过，重复帧不重算 GimbalYaw · int Camera → Solver GlobalBus，按帧号查历史，不唤醒计算 记录未命中，按项目规定决定是否输出有效结果 AimCommand · Command Detector → UartSink 新指令唤醒 UartSink，普通 Port 保留最新值 可跳过旧结果，接收端检查来源帧号 选择通信方式时，先问数据要保留多久。 同一调用链用函数参数。模块内多个过程共享当前状态时用 LocalBus。跨模块按时间回查时用 GlobalBus。需要唤醒下游处理新数据时用 Port。可靠交付会让发送方等待对端取走数据，双方必须能独立推进。确认取走也不能证明业务执行成功。 估算历史容量。 若姿态每 2 ms 写一份，最晚在采集后 12 ms 查询，期间最多又写入 6 份。包含原样本至少需要 7 个槽。再按实际突发量和调度抖动增加余量。扩容只能缓解淘汰，无法修复时钟不同步或样本尚未到达。 明确有效期。 跨线程保存图像或跨多次读取复用样本时保留共享句柄。不要长期缓存一次读取返回的裸指针。每份可变状态应写明谁负责更新，多个写入方还须约定更新顺序。详见 端口 和 存储 。 Topic 命名规范 用名字说明传递的内容，把连接关系留给拓扑图。 评审时遮住两端组件名，只看 Topic，读者应能判断这份数据是什么。若只是替换算法、调整线程或重命名组件，数据约定不变就保留原名。 采用 PascalCase，用英文单词和必要的数字。按“业务域 + 数据含义 + 可选限定词”组织，省略没有区分作用的部分。使用 GimbalPose 、 AimCommand ，避免下划线、空格和生僻缩写。 禁止用 AToB 拼接上下游名称。避免把厂商、接口、类名写入 Topic。不要用 Data 、 Info 或 Msg 代替具体含义，也不要给业务名称追加 Topic 、 Port 、 Bus 。 同一份载荷有多个出口时，按用途区分。相机图像可分成 AimImage 、 BuffImage 、 RecordImage 和 PreviewImage 。每路仍有独立的 Topic。若用途相同，优先使用稳定的空间标识，如 FrontImage 、 RearImage 。只有设备编号稳定且确有意义时才使用 Omni0Image 、 Omni1Image 。 Bus 按共享量或状态命名。时间键、更新频率和过期策略写进通信约定。框架已有的固定标识直接复用，例如参数表使用 tact::ParamTopic ，避免单独修改消费端。 数据类别 示例 名称要回答的问题 图像与观测 RawImage 、 ArmorObservations 、 BuffObservations 是原始输入，还是某类观测结果？ 跟踪结果分支 TrackedTarget 、 TelemetryTarget 、 DebugTarget 同一目标用于规划、遥测还是调试？ 控制量 ImageRouteMask 、 CommandSelection 是分发掩码，还是选路索引？ 请求与响应 DoubleRequest 、 DoubleResponse 请求执行什么操作，哪条是回复？ 共享与局部状态 GimbalPose 、 ChassisState 、 AimTrackerState 读取的是哪一份状态？ 命名风格由评审把关。编译期 Topic 区分大小写，改名会改变类型。迁移时同步更新发送端、接收端、输入触发器、路由模板和测试。对同一应用中的每个 Port Topic，使用接线检查确认恰好一入一出、载荷类型一致、交付方式匹配。Bus 可以有多个访问者。 5. 面对新需求，改哪一层 增加一个耗时的录像分支 给相机增加独立输出，使用新的 Topic 连接 Recorder。两路可以共享同一帧的只读句柄，每条 Wire 仍然只有一对端点。让 Recorder 独立等待，主动把录像处理放慢，再比较检测链的 P95 帧龄和录像跳帧数。参考 实验 A 。 如果录像必须逐帧完整，普通覆盖端口不能满足要求。先测持续写盘吞吐量并决定过载时允许阻塞谁。直接在采集线程等待录像确认，会把写盘延迟传给检测分支。 增加模式切换与多路合并 参考 实验 C ，由 ModeSource 在定时线程内依次发布掩码和选择索引，DataFanout 负责分发，DataSelector 负责选择输出。Router 没有独立线程，设计图中需要写出谁调用它。 切换时要特别检查旧结果。若业务不允许上一模式的结果进入新模式，可在输入和结果中携带模式代号及切换序号，输出前核对。用“切换后旧分支才返回”验证这条规则。 替换为带回调的设备 将 SDK 循环归给 Device。回调只发布本设备的数据，下游 Module 等待输入。启动期间要避免消费者尚未就绪时收到不可丢失的数据。停机时先阻止新回调，再解除阻塞、等待已有回调返回，最后释放它们仍可能访问的对象。参考 第 06 课 。 6. 先验证正确性，再测并发 在仓库根目录运行以下命令。依赖和可选构建项见 快速开始 。 首组输出为 correction=10 valid=1 invalid=2 。第 42 帧命中姿态，第 43 帧缺少姿态，第 44 帧没有目标。重复发送第 44 帧不会增加计数。默认运行 10 组，最后累计 10 条有效指令和 20 条无效指令。设备回调与停机示例见 第 06 课 与 第 34 课 。 验收场景 怎么制造 应观察什么 正常与无目标帧交替 回放已知帧号和有效标志 输出能追溯到输入，无效帧不沿用上一帧有效标志 姿态缺失 跳过一条指定时间键的写入 未命中计数增加，业务执行约定的降级动作 下游过慢 人为延长一个消费者的处理时间 覆盖链出现可解释的跳帧，关键链延迟仍在预算内 输入中断 停止图像发布，保持应用运行 独立的超时检测能发现断流，旧结果按约定失效 等待中停机 在没有新输入时请求停止 等待者退出，设备和框架线程均已回收，无销毁后访问 示例与部署的差距。 当前 Solver 在姿态或观测缺失时返回空，Aimer 仍发出带原帧号的无效指令。启动时写入的初值不会补上这次按帧号的查询。断流时输入触发模块可能不再运行，超时检测应由仍能运行的接收端或独立周期任务承担。上表是建议的验收计划。 7. 可复制的设计评审模板 每个新功能填一份。若仍有未确定的阈值，写清测量方法、负责人和决定时间。 项目 待填写内容 一拍的定义 起点事件、完成事件、输入与输出的关联标识 时延与吞吐 目标频率、最大帧龄、P95 预算、允许跳帧率、测量窗口 组件与线程 每个组件的职责、等待条件、调用者、线程归属 通信约定 Topic 的业务含义、载荷、生产者、消费者、覆盖或确认策略 状态与时间 写入责任、时钟基准、单位、历史容量、样本未命中策略 生命周期 初始化依赖、首帧就绪条件、停机唤醒、回收顺序 故障与验收 故障注入方法、预期结果、日志字段、通过阈值 评审时让一位没有参与实现的同学沿图追踪一帧，再让他解释“下一帧永远不来时，谁会发现并处理”。两个问题都能从设计中得到明确答案，再进入实现。画图约定见 StructView 绘图规范 。"
  ],
  [
    "Guideline.html#s0",
    "系统设计手册 / 1. 从输出定义一拍",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，"
  ],
  [
    "Guideline.html#s1",
    "系统设计手册 / 2. 先画一条能运行的链",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，"
  ],
  [
    "Guideline.html#s2",
    "系统设计手册 / 3. 按等待条件划分组件",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，"
  ],
  [
    "Guideline.html#s3",
    "系统设计手册 / 4. 给每条连接写清约定",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，"
  ],
  [
    "Guideline.html#s5",
    "系统设计手册 / 5. 面对新需求，改哪一层",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，"
  ],
  [
    "Guideline.html#s9",
    "系统设计手册 / 6. 先验证正确性，再测并发",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，"
  ],
  [
    "Guideline.html#s10",
    "系统设计手册 / 7. 可复制的设计评审模板",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 12 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例， 每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，"
  ],
  [
    "Encapsulation.html",
    "装配一个应用",
    "以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 组件与装配 。 1. 声明组件 在 Application 中依次放入相机、检测和录制模块。模块构造时接收父应用，登记各自的端口。相机向检测和录制分别输出一条线，两路可以独立消费。 2. 绑定状态 在初始化阶段绑定共享的云台姿态和检测模块内部的状态机。共享初值应先于消费者准备好。检测模块把姿态传给解算过程，算法本身只接收业务数据。 3. 验证一帧 先同步运行一次，确认检测和录制看到同一帧。再切换为连续运行，观察较慢的录制分支是否影响检测。停机时按 线程管理 回收设备和框架线程。 继续阅读 端口配对源码 端口与可靠交付 数据流机制"
  ],
  [
    "Encapsulation.html#s0",
    "装配一个应用 / 1. 声明组件",
    "以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 组件与装配 。 1. 声明组件 在 Application 中依次放入相机、检测和录制模块。模块构造时接收父应用，登记各自的端口。相机向检测和录制分别输出一条线，两路可以独立消费。 2. 绑定状态 在初始化阶段绑定共享的云台姿态和检测模块内部的状态机。共享初值应先于消费者准备好。检测模块把姿态传给解算过程，算法本身只接收业务数据。 3. 验证一帧 先同步运行一次，确认检测和录制看到同一帧。再切换为连续运行，观察较慢的录制分支是否影响检测。停机时按 线程管理 回收设备和框架线程。 继续阅读 端口配对源码 端口与可靠交付 数据流机制"
  ],
  [
    "Encapsulation.html#s1",
    "装配一个应用 / 2. 绑定状态",
    "以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 组件与装配 。 1. 声明组件 在 Application 中依次放入相机、检测和录制模块。模块构造时接收父应用，登记各自的端口。相机向检测和录制分别输出一条线，两路可以独立消费。 2. 绑定状态 在初始化阶段绑定共享的云台姿态和检测模块内部的状态机。共享初值应先于消费者准备好。检测模块把姿态传给解算过程，算法本身只接收业务数据。 3. 验证一帧 先同步运行一次，确认检测和录制看到同一帧。再切换为连续运行，观察较慢的录制分支是否影响检测。停机时按 线程管理 回收设备和框架线程。 继续阅读 端口配对源码 端口与可靠交付 数据流机制"
  ],
  [
    "Encapsulation.html#s2",
    "装配一个应用 / 3. 验证一帧",
    "以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 组件与装配 。 1. 声明组件 在 Application 中依次放入相机、检测和录制模块。模块构造时接收父应用，登记各自的端口。相机向检测和录制分别输出一条线，两路可以独立消费。 2. 绑定状态 在初始化阶段绑定共享的云台姿态和检测模块内部的状态机。共享初值应先于消费者准备好。检测模块把姿态传给解算过程，算法本身只接收业务数据。 3. 验证一帧 先同步运行一次，确认检测和录制看到同一帧。再切换为连续运行，观察较慢的录制分支是否影响检测。停机时按 线程管理 回收设备和框架线程。 继续阅读 端口配对源码 端口与可靠交付 数据流机制"
  ],
  [
    "Encapsulation.html#s3",
    "装配一个应用 / 继续阅读",
    "以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 组件与装配 。 1. 声明组件 在 Application 中依次放入相机、检测和录制模块。模块构造时接收父应用，登记各自的端口。相机向检测和录制分别输出一条线，两路可以独立消费。 2. 绑定状态 在初始化阶段绑定共享的云台姿态和检测模块内部的状态机。共享初值应先于消费者准备好。检测模块把姿态传给解算过程，算法本身只接收业务数据。 3. 验证一帧 先同步运行一次，确认检测和录制看到同一帧。再切换为连续运行，观察较慢的录制分支是否影响检测。停机时按 线程管理 回收设备和框架线程。 继续阅读 端口配对源码 端口与可靠交付 数据流机制"
  ],
  [
    "learn/01-first-run.html",
    "第一次运行：谁在调用 run？",
    "从一个周期心跳认识 init、spin 和停机。 先修 C++20 与 CMake 约 12 分钟 成功标志：改变停止条件后仍能看到计数并以 0 退出 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_01_first_run ./build-learn/examples/learn_01_first_run --fast 为什么学 如果分不清谁在调用 run，后面所有线程图都会画错。main 只负责装配和进入 spin。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_01_first_run ./build-learn/examples/learn_01_first_run --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 phase=main before_init ticks=0 phase=init component=Heartbeat phase=run ticks=1 thread=... phase=stop ticks=2 phase=main after_spin ticks=2 跟踪一帧 结构：所有权与通信 Application 持有 Heartbeat Heartbeat 使用 Timer<1000> 没有端口 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 wait Heartbeat 线程等待 Timer wake Timer 到期，框架调用 Heartbeat::run stop ticks 到达 limit 后 request_stop，spin 返回 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 构造 Application 时自动构造 Heartbeat，ticks 仍是 0。 init 只做一次性准备，不会增加 ticks。 spin 给模块开线程；run 由触发器调用，不是 main 循环。 本课关键变化 相对“写一个 while(true)”的差别是：停止条件写在模块里，框架负责回收线程。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string> #include <string_view> int main(int argc, char ** argv) { learn_01_first_run::Application app; auto & heartbeat = app.getComponent<learn_01_first_run::Heartbeat>(); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") heartbeat.limit = 2; if (arg.rfind(\"--limit=\", 0) == 0) heartbeat.limit = std::stoi(std::string(arg.substr(8))); } std::cout << \"phase=main before_init ticks=\" << heartbeat.ticks << std::endl; app.init(); app.spin(); std::cout << \"phase=main after_spin ticks=\" << heartbeat.ticks << std::endl; return heartbeat.ticks == heartbeat.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_01_FIRST_RUN_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_01_FIRST_RUN_APPLICATION_HPP #include <iostream> #include <thread> #include \"tact/tact.hpp\" namespace learn_01_first_run { using Host = tact::Application<>; /// 框架为该模块启动一条线程。Timer 到期后调用 run，而不是 main。 struct Heartbeat : tact::Module<Host, tact::Timer<1000>> { using Module::Module; int ticks = 0; int limit = 10; void init() override { std::cout << \"phase=init component=Heartbeat\" << std::endl; } void run() override { ++ticks; std::cout << \"phase=run ticks=\" << ticks << \" thread=\" << std::this_thread::get_id() << std::endl; if (ticks == limit) { std::cout << \"phase=stop ticks=\" << ticks << std::endl; this->parent().request_stop(); } } }; using Application = tact::Application<Heartbeat>; } // namespace learn_01_first_run #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 如果只调用 init 不调用 spin，ticks 会是多少？ 加上 --limit=3 或把 Timer 周期改成 500，比较完成拍数和用时。--fast 只缩短拍数，不改周期。 可恢复故障。 若在 init 前调用 spin_once，会得到必须先 Application::init() 的异常。见第 33 课与故障页「启动失败」。 自测 谁调用 Heartbeat::run？ 模块自己的框架线程在 Timer 唤醒后调用 run。main 不会在循环里调用它。 怎样证明程序正常退出？ 看到 phase=stop，进程退出码为 0，且 after_spin 的 ticks 等于 limit。 标记本课完成"
  ],
  [
    "learn/02-wiring.html",
    "两个模块如何连线",
    "故意把 Receiver 写在 Source 前面，观察同名端口如何自动接线。 先修 第 01 课 约 15 分钟 成功标志：结构导出显示 Source 在先；E1005 修复后 sample=7 通过 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_02_wiring ./build-learn/examples/learn_02_wiring --fast 为什么学 新成员常以为声明顺序就是构造顺序。第一次接线就应该看到真实编译诊断。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_02_wiring ./build-learn/examples/learn_02_wiring --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 construct Source order=1 construct Receiver order=2 structure=Source-before-Receiver sample=7 跟踪一帧 结构：所有权与通信 Receiver 声明在前 Source 因 RawSample 上游被先构造 OutPort/InPort 同名配对 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 construct 先构造 Source，再构造 Receiver wake Source 的 Timer 发布 7 wake Receiver 的 Listen 被唤醒并打印 sample=7 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 Application 仍按数据流先构造 Source。 struct_for_view() 的 children 顺序与构造顺序一致。 把接收端改成 double 会在编译期得到 TACT-E1005。 本课关键变化 本课第一次使用 InPort/OutPort/Listen。接线按 Topic 名字，不手写 connect。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_02_wiring::Application app; auto & receiver = app.getComponent<learn_02_wiring::Receiver>(); auto & source = app.getComponent<learn_02_wiring::Source>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") receiver.limit = 2; app.init(); const auto json = app.struct_for_view(); std::cout << json << std::endl; const auto children = json.find(\"\\\"children\\\"\"); const auto source_at = json.find(\"learn_02_wiring::Source\", children); const auto receiver_at = json.find(\"learn_02_wiring::Receiver\", children); if (children == std::string::npos || source_at == std::string::npos || receiver_at == std::string::npos || source_at > receiver_at || source.constructed >= receiver.constructed) { std::cout << \"structure=unordered\" << std::endl; return 1; } std::cout << \"structure=Source-before-Receiver ctor_source=\" << source.constructed << \" ctor_receiver=\" << receiver.constructed << std::endl; app.spin(); return receiver.result == 6 + receiver.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_02_WIRING_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_02_WIRING_APPLICATION_HPP #include <atomic> #include <iostream> #include <thread> #include \"tact/tact.hpp\" namespace learn_02_wiring { using Host = tact::Application<>; inline std::atomic<int> g_construct_order{0}; /// 从 7 开始逐拍递增。 struct Source : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, \"RawSample\">> { using Module::Module; int sample = 7; int constructed = 0; explicit Source(Host & host) : Module(host) { constructed = ++g_construct_order; std::cout << \"construct Source order=\" << constructed << std::endl; } void run() override { send<\"RawSample\">(sample++); } }; /// 只在有数据时更新结果。 struct Receiver : tact::Module<Host, tact::Listen<\"RawSample\">, tact::InPort<int, \"RawSample\">> { using Module::Module; int result = -1; int limit = 10; int constructed = 0; explicit Receiver(Host & host) : Module(host) { constructed = ++g_construct_order; std::cout << \"construct Receiver order=\" << constructed << std::endl; } void run() override { const auto * input = get<\"RawSample\">(); if (!input) return; result = *input; std::cout << \"sample=\" << result << \" thread=\" << std::this_thread::get_id() << std::endl; if (result >= 6 + limit) this->parent().request_stop(); } }; /// 刻意先写接收端。框架按 RawSample 的流向先构造 Source。 using Application = tact::Application<Receiver, Source>; } // namespace learn_02_wiring #endif 禁用脚本时请从下方文本框手动复制。 broken.cpp 复制源码 #include \"application.hpp\" namespace learn_02_wiring { /// 故意用 double 接收 int。主诊断是 [TACT-E1005]。把 double 改回 int 后可通过。 using WrongReceiver = tact::Module<Host, tact::SelfTrigger, tact::InPort<double, \"RawSample\">>; struct BrokenApplication : tact::Application<Source, WrongReceiver> {}; } // namespace learn_02_wiring int main() {} 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 若把 Application 写成 ，第一个被构造的是谁？ 运行后检查 JSON 里 Source 是否出现在 Receiver 之前。再编译 broken.cpp 看 E1005。 可恢复故障。 载荷类型不一致是编译失败，不是运行期。把 double 改回 int 后默认目标可通过。 自测 没写 connect，消息怎么到？ 同一 Topic 恰好一对 InPort/OutPort，框架在编译期配对。 E1005 的第一条证据是什么？ 编译器 static_assert 文本中的 [TACT-E1005]，而不是“编译失败”四个字。 标记本课完成"
  ],
  [
    "learn/03-wakeup.html",
    "相机暂停一秒，接收端还会运行吗？",
    "同一生产者，对比 Timer 接收和 Listen 接收。 先修 第 02 课 约 20 分钟 成功标志：A 组暂停期仍运行且不同版本不增加；B 组等待后能恢复 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_03_wakeup ./build-learn/examples/learn_03_wakeup --fast --group=A 为什么学 02 和 04 看起来都在收数字，但唤醒条件完全不同。暂停相机会把差别变成可观察的日志。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_03_wakeup ./build-learn/examples/learn_03_wakeup --fast --group=A 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 group=A role=camera phase=publish id=1 group=A role=camera phase=pause group=A role=detector run=... last=1 distinct=1 group=A role=camera phase=resume group=A published=2 detector_runs=... distinct=2 pause_runs=>0 pause_distinct=0 跟踪一帧 结构：所有权与通信 Camera Timer<200> 发布 RawFrame A: Detector Timer<50> 读最新值 B: Detector Listen 等待输入 Watchdog Timer<50> 负责停机 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 publish 生产者发出帧 1 wait A 组继续按 50 ms 醒来；B 组处理完后等待 pause 生产者停发约 1 秒，排除在途事件后再统计 resume 双方都能读到新帧 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 两组共享生产节奏、载荷和 Watchdog 停止条件。唯一变量是接收触发器。 A 组 pause_runs>0 且 pause_distinct 接近 0：执行不等于消费新版本。 B 组处理完已有事件后保持等待，恢复后 distinct 再增加。 若开启 TACT_RUNTIME_STATS，日志中的 framework_consume 才是框架版本统计。业务编号 last/distinct 有局限，不能冒称框架版本。 本课关键变化 不要用固定次数做跨机器断言。看暂停窗口内 run 与 distinct 的相对关系。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string> #include <string_view> namespace { void apply_fast(learn_03_wakeup::Camera & camera, learn_03_wakeup::Watchdog & watchdog) { camera.pause_after = 1; camera.drain_ticks = 2; camera.pause_ticks = 5; camera.resume_count = 1; watchdog.limit = 60; } template <typename Detector> int summarize(const char * group, learn_03_wakeup::Camera & camera, Detector & detector) { const int published = learn_03_wakeup::probe.published.load(); const int runs = detector.runs; const int distinct = detector.distinct; const int pause_runs = learn_03_wakeup::probe.runs_pause_exit.load() - learn_03_wakeup::probe.runs_pause_enter.load(); const int pause_distinct = learn_03_wakeup::probe.distinct_pause_exit.load() - learn_03_wakeup::probe.distinct_pause_enter.load(); std::cout << \"group=\" << group << \" published=\" << published << \" detector_runs=\" << runs << \" distinct=\" << distinct << \" pause_runs=\" << pause_runs << \" pause_distinct=\" << pause_distinct << std::endl; const bool recovered = distinct >= camera.pause_after + camera.resume_count; const bool pause_ok = (group[0] == 'A') ? (pause_runs > 0) : (pause_runs <= 2); return published >= 2 && recovered && pause_ok && distinct == published ? 0 : 1; } } // namespace int main(int argc, char ** argv) { bool fast = false; bool health = false; std::string group = \"A\"; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--health\") health = true; if (arg == \"--group=A\" || arg == \"A\") group = \"A\"; if (arg == \"--group=B\" || arg == \"B\") group = \"B\"; } learn_03_wakeup::reset_probe(); if (health) { learn_03_wakeup::HealthApp app; auto & camera = app.getComponent<learn_03_wakeup::Camera>(); auto & detector = app.getComponent<learn_03_wakeup::ListenDetector>(); auto & watchdog = app.getComponent<learn_03_wakeup::Watchdog>(); camera.group = \"H\"; detector.group = \"H\"; if (fast) apply_fast(camera, watchdog); app.init(); app.spin(); std::cout << \"group=H health_reports=\" << app.getComponent<learn_03_wakeup::Health>().reports << std::endl; return summarize(\"H\", camera, detector); } if (group == \"B\") { learn_03_wakeup::ListenApp app; auto & camera = app.getComponent<learn_03_wakeup::Camera>(); auto & detector = app.getComponent<learn_03_wakeup::ListenDetector>(); auto & watchdog = app.getComponent<learn_03_wakeup::Watchdog>(); camera.group = \"B\"; detector.group = \"B\"; if (fast) apply_fast(camera, watchdog); app.init(); app.spin(); return summarize(\"B\", camera, detector); } learn_03_wakeup::TimerApp app; auto & camera = app.getComponent<learn_03_wakeup::Camera>(); auto & detector = app.getComponent<learn_03_wakeup::TimerDetector>(); auto & watchdog = app.getComponent<learn_03_wakeup::Watchdog>(); camera.group = \"A\"; detector.group = \"A\"; if (fast) apply_fast(camera, watchdog); app.init(); app.spin(); return summarize(\"A\", camera, detector); } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_03_WAKEUP_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_03_WAKEUP_APPLICATION_HPP #include <atomic> #include <iostream> #include <mutex> #include <thread> #include \"tact/tact.hpp\" namespace learn_03_wakeup { using Host = tact::Application<>; struct Frame { int id; }; /// 两组共用的观测探针。只用于实验记录，不是业务状态。 struct Probe { std::atomic<int> phase{0}; std::atomic<int> published{0}; std::atomic<int> detector_runs{0}; std::atomic<int> distinct{0}; std::atomic<int> runs_pause_enter{0}; std::atomic<int> runs_pause_exit{0}; std::atomic<int> distinct_pause_enter{0}; std::atomic<int> distinct_pause_exit{0}; std::mutex mu; int last_id = -1; }; inline Probe probe; inline void reset_probe() { probe.phase = 0; probe.published = 0; probe.detector_runs = 0; probe.distinct = 0; probe.runs_pause_enter = 0; probe.runs_pause_exit = 0; probe.distinct_pause_enter = 0; probe.distinct_pause_exit = 0; std::lock_guard<std::mutex> lock(probe.mu); probe.last_id = -1; } /// 每 200 ms 发布递增帧号。中间停止发送约一秒，再恢复。停机由 Watchdog 负责。 struct Camera : tact::Module<Host, tact::Timer<200>, tact::OutPort<Frame, \"RawFrame\">> { using Module::Module; const char * group = \"A\"; int next = 1; int pause_after = 5; int drain_ticks = 2; int pause_ticks = 5; int resume_count = 5; int silent = 0; enum class Stage { Publish, Drain, Pause, Resume, Idle }; Stage stage = Stage::Publish; int sent_before_pause = 0; int sent_after_pause = 0; void snapshot_pause_enter() { probe.runs_pause_enter = probe.detector_runs.load(); probe.distinct_pause_enter = probe.distinct.load(); probe.phase = 1; std::cout << \"group=\" << group << \" role=camera phase=pause published=\" << probe.published.load() << std::endl; } void snapshot_pause_exit() { probe.runs_pause_exit = probe.detector_runs.load(); probe.distinct_pause_exit = probe.distinct.load(); probe.phase = 2; std::cout << \"group=\" << group << \" role=camera phase=resume\" << std::endl; } void run() override { switch (stage) { case Stage::Publish: send<\"RawFrame\">(Frame{next}); ++probe.published; std::cout << \"group=\" << group << \" role=camera phase=publish id=\" << next << \" thread=\" << std::this_thread::get_id() << std::endl; ++next; if (++sent_before_pause >= pause_after) stage = Stage::Drain; break; case Stage::Drain: if (++silent >= drain_ticks) { silent = 0; snapshot_pause_enter(); stage = Stage::Pause; } break; case Stage::Pause: if (++silent >= pause_ticks) { snapshot_pause_exit(); stage = Stage::Resume; } break; case Stage::Resume: send<\"RawFrame\">(Frame{next}); ++probe.published; std::cout << \"group=\" << group << \" role=camera phase=publish id=\" << next << \" thread=\" << std::this_thread::get_id() << std::endl; ++next; if (++sent_after_pause >= resume_count) stage = Stage::Idle; break; case Stage::Idle: break; } } }; template <typename Trigger> struct Detector : tact::Module<Host, Trigger, tact::InPort<Frame, \"RawFrame\">> { using Base = tact::Module<Host, Trigger, tact::InPort<Frame, \"RawFrame\">>; using Base::Base; const char * group = \"A\"; int last = -1; int runs = 0; int distinct = 0; void run() override { ++runs; ++probe.detector_runs; const Frame * frame = this->template get<\"RawFrame\">(); int id = -1; if (frame) { id = frame->id; if (id != last) { last = id; ++distinct; ++probe.distinct; std::lock_guard<std::mutex> lock(probe.mu); probe.last_id = id; } } #if TACT_RUNTIME_STATS const auto consume = static_cast<const tact::InPort<Frame, \"RawFrame\"> &>(*this).stats().consume_count.load(); std::cout << \"group=\" << group << \" role=detector run=\" << runs << \" last=\" << id << \" distinct=\" << distinct << \" framework_consume=\" << consume << \" thread=\" << std::this_thread::get_id() << std::endl; #else std::cout << \"group=\" << group << \" role=detector run=\" << runs << \" last=\" << id << \" distinct=\" << distinct << \" thread=\" << std::this_thread::get_id() << std::endl; #endif } }; using TimerDetector = Detector<tact::Timer<50>>; using ListenDetector = Detector<tact::Listen<\"RawFrame\">>; /// 独立停止条件，不依赖最后一帧抵达。 struct Watchdog : tact::Module<Host, tact::Timer<50>> { using Module::Module; int ticks = 0; int limit = 200; void run() override { if (++ticks >= limit) this->parent().request_stop(); } }; /// 即使相机断流也定期输出健康状态。检测仍只随新帧运行。 struct Health : tact::Module<Host, tact::Timer<200>> { using Module::Module; const char * group = \"H\"; int reports = 0; void run() override { std::lock_guard<std::mutex> lock(probe.mu); ++reports; std::cout << \"group=\" << group << \" role=health last_id=\" << probe.last_id << \" reports=\" << reports << std::endl; } }; using TimerApp = tact::Application<Camera, TimerDetector, Watchdog>; using ListenApp = tact::Application<Camera, ListenDetector, Watchdog>; using HealthApp = tact::Application<Camera, ListenDetector, Health, Watchdog>; using Application = TimerApp; } // namespace learn_03_wakeup #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 暂停期间 A 组的 run 次数会不会继续增加？B 组呢？ 先运行 --group=A，再运行 --group=B。比较 pause_runs 与 pause_distinct。--fast 仍包含一次发布、完整暂停和恢复。 可恢复故障。 若程序卡死，通常是用最后一帧当停止条件。本课用 Watchdog，避免最后一帧未到导致无法退出。 自测 执行次数和不同版本消费有什么差别？ Timer 接收端会反复 run 并读到同一帧；Listen 在没有新 generation 时不会被唤醒。 断流时如何继续输出健康状态？ 检测仍用 Listen；另加独立 Timer 监视器读取线程安全的最后进度。运行 --health 查看参考实现。 标记本课完成"
  ],
  [
    "learn/04-threads.html",
    "多一个步骤要不要多一条线程",
    "把同一计算分别放进 Module 和 Process，比较线程与等待点。 先修 第 03 课 / 快照 1 约 15 分钟 成功标志：两种设计输出相同 offset=7，并能指出多出来的等待点 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_04_threads ./build-learn/examples/learn_04_threads --fast 为什么学 多一个处理步骤不等于多一条线程。同步 Process 在所属模块的 run 里直接调用。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_04_threads ./build-learn/examples/learn_04_threads --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 mode=module offset=7 received=2 mode=process offset=7 received=2 跟踪一帧 结构：所有权与通信 Module 方案：Source / Calibrator / Sink 三条模块线程 Process 方案：Replay 与 Detector+Process，Calibrator 不再占线程 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 wake Source/Replay 发布帧 42 sync Process 方案在同一 Detector 线程内计算 offset cover 模块之间的普通端口仍可能覆盖 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 运行默认模式，再加 --process。 对比日志中的 thread= 是否相同。 本课关键变化 Process 没有自己的框架线程，也不能声明与 Module 平级。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { bool process = false; bool fast = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--process\") process = true; } if (process) { learn_04_threads::ProcessApp app; auto & replay = app.getComponent<learn_04_threads::Replay>(); auto & sink = app.getComponent<learn_04_threads::Sink>(); if (fast) { replay.limit = 2; sink.limit = 2; } app.init(); app.spin(); std::cout << \"mode=process offset=\" << sink.last << \" received=\" << sink.received << std::endl; return sink.last == 7 && sink.received == replay.limit ? 0 : 1; } learn_04_threads::ModuleApp app; auto & source = app.getComponent<learn_04_threads::Source>(); auto & sink = app.getComponent<learn_04_threads::Sink>(); if (fast) { source.limit = 2; sink.limit = 2; } app.init(); app.spin(); std::cout << \"mode=module offset=\" << sink.last << \" received=\" << sink.received << std::endl; return sink.last == 7 && sink.received == source.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_04_THREADS_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_04_THREADS_APPLICATION_HPP #include <iostream> #include <thread> #include \"tact/tact.hpp\" namespace learn_04_threads { using Host = tact::Application<>; struct Frame { int id; int pixel; }; struct Command { int id; int offset; }; inline int offset_of(int pixel) { return pixel - 320; } struct Source : tact::Module<Host, tact::Timer<200>, tact::OutPort<Frame, \"RawFrame\">> { using Module::Module; int next = 42; int limit = 10; void run() override { if (next >= 42 + limit) return; send<\"RawFrame\">(Frame{next, 327}); std::cout << \"role=source id=\" << next << \" thread=\" << std::this_thread::get_id() << std::endl; ++next; } }; struct Calibrator : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<Frame, \"RawFrame\">, tact::OutPort<Command, \"AimCommand\">> { using Module::Module; void run() override { const Frame * frame = get<\"RawFrame\">(); if (!frame) return; send<\"AimCommand\">(Command{frame->id, offset_of(frame->pixel)}); std::cout << \"role=calibrator id=\" << frame->id << \" thread=\" << std::this_thread::get_id() << std::endl; } }; struct Sink : tact::Module<Host, tact::Listen<\"AimCommand\">, tact::InPort<Command, \"AimCommand\">> { using Module::Module; int last = 0; int received = 0; int limit = 10; void run() override { const Command * cmd = get<\"AimCommand\">(); if (!cmd) return; last = cmd->offset; ++received; std::cout << \"role=sink id=\" << cmd->id << \" offset=\" << cmd->offset << \" thread=\" << std::this_thread::get_id() << std::endl; if (received >= limit) this->parent().request_stop(); } }; using ModuleApp = tact::Application<Source, Calibrator, Sink>; struct Detector; struct Correct : tact::Process<Detector> { using Process::Process; int apply(int pixel) const { return offset_of(pixel); } }; struct Detector : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<Frame, \"RawFrame\">, tact::OutPort<Command, \"AimCommand\">> { using Module::Module; Correct correct{*this}; void run() override { const Frame * frame = get<\"RawFrame\">(); if (!frame) return; const int offset = correct.apply(frame->pixel); send<\"AimCommand\">(Command{frame->id, offset}); std::cout << \"role=process id=\" << frame->id << \" offset=\" << offset << \" thread=\" << std::this_thread::get_id() << std::endl; } }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::OutPort<Frame, \"RawFrame\">> { using Module::Module; int next = 42; int limit = 10; void run() override { if (next >= 42 + limit) return; send<\"RawFrame\">(Frame{next, 327}); ++next; } }; using ProcessApp = tact::Application<Replay, Detector, Sink>; using Application = ModuleApp; } // namespace learn_04_threads #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 若把校准做成第三个 Module，会多出哪个等待点？ 只改 --process，保持输入像素 327。 可恢复故障。 若 Sink 收不到，检查 Listen 的 Topic 是否与上游 OutPort 一致。 自测 为什么输出一致仍可能架构不同？ 业务公式相同，但等待、覆盖和停机边界不同。 何时值得新增 Module？ 当该步骤需要独立等待条件或独立节奏时。 标记本课完成"
  ],
  [
    "learn/05-assembly.html",
    "Application 怎样装配",
    "反向声明三级流水线，观察 Depends、缺失依赖和实例隔离。 先修 第 04 课 约 15 分钟 成功标志：init_source=1，隔离实例输出不同，反馈环可以运行 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_05_assembly ./build-learn/examples/learn_05_assembly --fast 为什么学 构造顺序、初始化顺序和线程执行顺序是三件不同的事。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_05_assembly ./build-learn/examples/learn_05_assembly --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 init Source order=1 init Mid order=2 init Sink order=3 calibrated=5 跟踪一帧 结构：所有权与通信 声明顺序 Sink, Mid, Source Depends<Source> 强制 Mid 在 Source 之后 端口上游优先于声明顺序 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 construct Source → Mid → Sink init 同一顺序调用 init run 各模块按自己的触发器运行，不能从构造顺序推断 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 查看 struct_for_view JSON。 再运行 --isolate 与 --feedback。 本课关键变化 数据反馈环不等于 Depends 循环。后者会拒绝编译。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> #include <thread> int main(int argc, char ** argv) { bool fast = false; bool isolate = false; bool feedback = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--isolate\") isolate = true; if (arg == \"--feedback\") feedback = true; } if (feedback) { learn_05_assembly::FeedbackApp app; auto & ping = app.getComponent<learn_05_assembly::Ping>(); if (fast) ping.limit = 2; app.init(); app.spin(); std::cout << \"feedback_ok=\" << app.getComponent<learn_05_assembly::Pong>().last << std::endl; return app.getComponent<learn_05_assembly::Pong>().last >= 1 ? 0 : 1; } if (isolate) { learn_05_assembly::g_init_order = 0; learn_05_assembly::PipelineApp first; learn_05_assembly::g_init_order = 0; learn_05_assembly::PipelineApp second; const int n = fast ? 2 : 4; first.getComponent<learn_05_assembly::Source>().limit = n; second.getComponent<learn_05_assembly::Source>().limit = n; first.getComponent<learn_05_assembly::Sink>().limit = n; second.getComponent<learn_05_assembly::Sink>().limit = n; first.getComponent<learn_05_assembly::Source>().sample = 7; second.getComponent<learn_05_assembly::Source>().sample = 20; first.init(); second.init(); std::jthread worker([&] { first.spin(); }); second.spin(); worker.join(); const int a = first.getComponent<learn_05_assembly::Sink>().result; const int b = second.getComponent<learn_05_assembly::Sink>().result; std::cout << \"first=\" << a << \" second=\" << b << std::endl; return a != b && a > 0 && b > 0 ? 0 : 1; } learn_05_assembly::g_init_order = 0; learn_05_assembly::PipelineApp app; auto & source = app.getComponent<learn_05_assembly::Source>(); auto & mid = app.getComponent<learn_05_assembly::Mid>(); auto & sink = app.getComponent<learn_05_assembly::Sink>(); if (fast) { source.limit = 2; sink.limit = 2; } app.init(); const auto json = app.struct_for_view(); const auto children = json.find(\"\\\"children\\\"\"); const bool source_first = json.find(\"learn_05_assembly::Source\", children) < json.find(\"learn_05_assembly::Mid\", children); std::cout << json << std::endl; std::cout << \"init_source=\" << source.init_order << \" init_mid=\" << mid.init_order << \" init_sink=\" << sink.init_order << std::endl; app.spin(); return source_first && source.init_order == 1 && mid.init_order == 2 && sink.result > 0 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_05_ASSEMBLY_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_05_ASSEMBLY_APPLICATION_HPP #include <atomic> #include <iostream> #include \"tact/tact.hpp\" namespace learn_05_assembly { using Host = tact::Application<>; inline std::atomic<int> g_init_order{0}; struct Source : tact::Module<Host, tact::Timer<200>, tact::OutPort<int, \"RawSample\">> { using Module::Module; int sample = 7; int limit = 10; int sent = 0; int init_order = 0; void init() override { init_order = ++g_init_order; std::cout << \"init Source order=\" << init_order << std::endl; } void run() override { if (sent >= limit) return; send<\"RawSample\">(sample++); ++sent; } }; struct Mid : tact::Module<Host, tact::Listen<\"RawSample\">, tact::InPort<int, \"RawSample\">, tact::OutPort<int, \"CalibratedSample\">, tact::Depends<Source>> { using Module::Module; int init_order = 0; void init() override { init_order = ++g_init_order; (void)getComponent<Source>().sample; std::cout << \"init Mid order=\" << init_order << std::endl; } void run() override { if (const int * sample = get<\"RawSample\">()) send<\"CalibratedSample\">(*sample - 2); } }; struct Sink : tact::Module<Host, tact::Listen<\"CalibratedSample\">, tact::InPort<int, \"CalibratedSample\">> { using Module::Module; int result = -1; int received = 0; int limit = 10; int init_order = 0; void init() override { init_order = ++g_init_order; std::cout << \"init Sink order=\" << init_order << std::endl; } void run() override { if (const int * input = get<\"CalibratedSample\">()) { result = *input; ++received; std::cout << \"calibrated=\" << result << std::endl; if (received >= limit) this->parent().request_stop(); } } }; /// 反向声明三级管线。Depends 与端口上游仍先构造 Source。 using PipelineApp = tact::Application<Sink, Mid, Source>; using Application = PipelineApp; struct Ping : tact::Module<Host, tact::Timer<200>, tact::OutPort<int, \"Ping\">, tact::InPort<int, \"Pong\">> { using Module::Module; int ticks = 0; int limit = 10; void run() override { send<\"Ping\">(++ticks); if (ticks >= limit) this->parent().request_stop(); } }; struct Pong : tact::Module<Host, tact::Listen<\"Ping\">, tact::InPort<int, \"Ping\">, tact::OutPort<int, \"Pong\">> { using Module::Module; int last = 0; void run() override { if (const int * ping = get<\"Ping\">()) { last = *ping; send<\"Pong\">(last); std::cout << \"feedback=\" << last << std::endl; } } }; /// 数据反馈环合法；Depends 循环才会被拒绝。 using FeedbackApp = tact::Application<Ping, Pong>; } // namespace learn_05_assembly #endif 禁用脚本时请从下方文本框手动复制。 broken.cpp 复制源码 #include \"tact/tact.hpp\" using Host = tact::Application<>; struct Needed : tact::Initial<Host> { using Initial::Initial; }; struct Client : tact::Module<Host, tact::Timer<1>, tact::Depends<Needed>> { using Module::Module; }; int main() { tact::Application<Client> app; } 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 把 Mid 的 Depends 删掉会在什么阶段失败？ 编译 examples/learn/05_assembly/broken.cpp，应看到缺少 Depends。 可恢复故障。 从构造函数里 getComponent 会失败，因为依赖在全部 Slot 构造完后才绑定。 自测 为什么 Sink 声明在最前仍最后初始化？ 它依赖校准样本，属于下游。 两个 Application 实例为何互不影响？ PortBank 和组件状态按实例隔离。 标记本课完成"
  ],
  [
    "learn/06-device.html",
    "模拟设备接入",
    "Timer 驱动模拟回放，Device 发布帧，Detector 被唤醒。 先修 第 05 课 约 15 分钟 成功标志：一条带帧号和线程标识的时间线，能指出谁调用设备回调 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_06_device ./build-learn/examples/learn_06_device --fast 为什么学 Device 自己没有框架线程。回调跑在调用 replay 的那条线程上。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_06_device ./build-learn/examples/learn_06_device --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 role=replay id=42 thread=... role=device_callback id=42 thread=... role=detector id=42 thread=... 跟踪一帧 结构：所有权与通信 Replay Timer 线程调用 Camera.replay Camera 是 Device，不 spin Detector Listen RawFrame 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 wake Replay 线程到期 callback 同一线程进入 Camera::replay 并 send wake Detector 线程被 Listen 唤醒 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 比较 replay 与 device_callback 的 thread 是否相同。 本课关键变化 取得组件引用不会自动解决并发安全。谁写、谁读、对象寿命都要写明。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_06_device::Application app; auto & replay = app.getComponent<learn_06_device::Replay>(); auto & detector = app.getComponent<learn_06_device::Detector>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") { replay.limit = 2; detector.limit = 2; } app.init(); app.spin(); std::cout << \"frame=\" << detector.last << \" received=\" << detector.received << std::endl; return detector.last == 41 + replay.limit && detector.received == replay.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_06_DEVICE_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_06_DEVICE_APPLICATION_HPP #include <iostream> #include <thread> #include \"tact/tact.hpp\" namespace learn_06_device { using Host = tact::Application<>; struct Frame { int id; }; struct Camera : tact::Device<Host, tact::OutPort<Frame, \"RawFrame\">> { using Device::Device; void replay(int id) { std::cout << \"role=device_callback id=\" << id << \" thread=\" << std::this_thread::get_id() << std::endl; send<\"RawFrame\">(Frame{id}); } }; struct Detector : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<Frame, \"RawFrame\">> { using Module::Module; int last = -1; int received = 0; int limit = 10; void run() override { const Frame * frame = get<\"RawFrame\">(); if (!frame) return; last = frame->id; ++received; std::cout << \"role=detector id=\" << frame->id << \" thread=\" << std::this_thread::get_id() << std::endl; if (received >= limit) this->parent().request_stop(); } }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>> { using Module::Module; int next = 42; int limit = 10; void run() override { std::cout << \"role=replay id=\" << next << \" thread=\" << std::this_thread::get_id() << std::endl; if (next >= 42 + limit) return; getComponent<Camera>().replay(next++); } }; using Application = tact::Application<Camera, Detector, Replay>; } // namespace learn_06_device #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 Device 的 send 发生在哪条线程？ 把 Replay 周期改短，观察 Detector 是否跟得上。 可恢复故障。 若 Detector 无输出，先确认 Listen 名字与 OutPort 一致，再看 Replay 是否真正调用了 replay。 自测 Application::spin 会不会给 Device 开线程？ 不会。Device 被跳过。 SDK 回调如果来自外部线程意味着什么？ 下游仍可能在 Detector 线程消费，跨线程只通过端口。 标记本课完成"
  ],
  [
    "learn/07-dedup.html",
    "识别重复帧",
    "同一编号重复输入时，处理端只产生一次新结果。 先修 快照 2 约 15 分钟 成功标志：produced=3 且出现 dedup id=44 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_07_dedup ./build-learn/examples/learn_07_dedup --fast 为什么学 末端少一条日志不能证明去重发生在处理端。要把去重证据打在 Detector。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_07_dedup ./build-learn/examples/learn_07_dedup --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 result id=42 produced=1 result id=43 produced=2 result id=44 produced=3 dedup id=44 produced=3 跟踪一帧 结构：所有权与通信 先用成员 last_member 再用 LocalBus ProcessedFrame 让同步过程共享 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 publish 42、43、44 dedup 第二次 44 在 Detector 被丢弃 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 默认用成员状态。加 --bus 改用 LocalBus。 本课关键变化 只有同步过程需要共享同一槽时才引入 LocalBus。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_07_dedup::Application app; auto & detector = app.getComponent<learn_07_dedup::Detector>(); auto & replay = app.getComponent<learn_07_dedup::Replay>(); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") replay.limit = 4; if (arg == \"--bus\") detector.use_bus = true; } app.init(); app.spin(); std::cout << \"produced=\" << detector.produced << \" duplicates=\" << detector.duplicates << std::endl; return detector.produced == 3 && detector.duplicates >= 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_07_DEDUP_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_07_DEDUP_APPLICATION_HPP #include <iostream> #include \"tact/tact.hpp\" namespace learn_07_dedup { using Host = tact::Application<>; struct Frame { int id; }; struct Camera : tact::Device<Host, tact::OutPort<Frame, \"RawFrame\">> { using Device::Device; void replay(int id) { send<\"RawFrame\">(Frame{id}); } }; struct Detector : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<Frame, \"RawFrame\">, tact::OutPort<int, \"AimCommand\">> { using Module::Module; int last_member = -1; tact::LocalRW<int, \"ProcessedFrame\"> last_bus; int produced = 0; int duplicates = 0; int seen = 0; bool use_bus = false; void init() override { InitBus(last_bus); } void run() override { const Frame * frame = get<\"RawFrame\">(); if (!frame) return; ++seen; const int previous = use_bus ? last_bus.get_or(-1) : last_member; if (frame->id <= previous) { ++duplicates; std::cout << \"dedup id=\" << frame->id << \" produced=\" << produced << std::endl; if (duplicates >= 1 && produced >= 3) this->parent().request_stop(); return; } if (use_bus) last_bus.put(frame->id); else last_member = frame->id; ++produced; send<\"AimCommand\">(frame->id); std::cout << \"result id=\" << frame->id << \" produced=\" << produced << std::endl; } }; struct Sink : tact::Module<Host, tact::Listen<\"AimCommand\">, tact::InPort<int, \"AimCommand\">> { using Module::Module; int received = 0; void run() override { if (get<\"AimCommand\">()) ++received; } }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>> { using Module::Module; int tick = 0; int limit = 4; void run() override { const int ids[] = {42, 43, 44, 44}; if (tick < 8) getComponent<Camera>().replay(ids[tick % 4]); ++tick; } }; using Application = tact::Application<Camera, Detector, Sink, Replay>; } // namespace learn_07_dedup #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 重复 44 时 UART 少一条记录，是否足以证明 Detector 去重？ 对照 produced 与 duplicates，不要只看下游条数。 可恢复故障。 若 duplicates=0，检查停止条件是否在第四拍之前就退出。 自测 何时不必用总线？ 状态只被一个模块的 run 使用时，成员变量就够。 take 能证明去重吗？ 不能。take 只表示接收确认。 标记本课完成"
  ],
  [
    "learn/08-pose.html",
    "姿态还没到",
    "对比 Initial、已绑定空槽和未绑定句柄。 先修 第 07 课 约 15 分钟 成功标志：初值可读取；空槽可恢复；未绑定报 E4009 而不是 E4007 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_08_pose ./build-learn/examples/learn_08_pose --fast 为什么学 “还没有数据”和“句柄根本没绑上”修复方式不同。E4007 目前没有独立检测，不能拿来讲空槽。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_08_pose ./build-learn/examples/learn_08_pose --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 initial=8 missing=0 missing=1 recovered=15 unbound=...TACT-E4009... 跟踪一帧 结构：所有权与通信 Home 在 init 写入 GimbalYaw Aim 只读；未 InitBus 则未绑定 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 init Initial 写入安全初值 empty 无 Home 时 latest() 为空 write 写入后恢复 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 默认 --fast 走 Initial。 --empty 复现空槽。 --unbound 复现 E4009。 本课关键变化 空槽 latest() 为空；value() 对空槽抛普通异常。未绑定才是 E4009。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { bool fast = false; std::string mode = \"initial\"; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--empty\") mode = \"empty\"; if (arg == \"--unbound\") mode = \"unbound\"; } if (mode == \"unbound\") { learn_08_pose::UnboundApp app; auto & aim = app.getComponent<learn_08_pose::Aim>(); aim.bind = false; if (fast) aim.limit = 2; app.init(); app.spin(); const bool hit = aim.error.find(\"TACT-E4009\") != std::string::npos || aim.error.find(\"未绑定\") != std::string::npos; std::cout << \"unbound_ok=\" << hit << std::endl; return hit ? 0 : 1; } if (mode == \"empty\") { learn_08_pose::EmptyApp app; auto & aim = app.getComponent<learn_08_pose::Aim>(); if (fast) aim.limit = 4; app.init(); app.spin(); std::cout << \"missing=\" << aim.missing << \" recovered=\" << aim.recovered << std::endl; return aim.missing >= 1 && aim.recovered == 15 ? 0 : 1; } learn_08_pose::BoundApp app; auto & aim = app.getComponent<learn_08_pose::Aim>(); if (fast) aim.limit = 2; app.init(); app.spin(); std::cout << \"initial=\" << aim.recovered << \" missing=\" << aim.missing << std::endl; return aim.recovered >= 8 && aim.missing == 0 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_08_POSE_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_08_POSE_APPLICATION_HPP #include <iostream> #include <stdexcept> #include <string> #include \"tact/tact.hpp\" namespace learn_08_pose { using Host = tact::Application<>; struct Home : tact::Initial<Host> { using Initial::Initial; void init() override { init_memory<int, \"GimbalYaw\">(8); } }; struct Aim : tact::Module<Host, tact::Timer<200>> { using Module::Module; tact::GlobalRead<int, \"GimbalYaw\"> yaw; tact::GlobalWrite<int, \"GimbalYaw\"> writer; int ticks = 0; int limit = 10; int missing = 0; int recovered = 0; bool bind = true; bool skip_initial = false; std::string error; void init() override { if (bind) { InitBus(yaw); InitBus(writer); if (yaw.latest() == nullptr) ++missing; } } void run() override { ++ticks; if (!bind) { try { (void)yaw.value(); } catch (const std::exception & e) { error = e.what(); std::cout << \"unbound=\" << error << std::endl; this->parent().request_stop(); return; } } if (ticks == 1 && yaw.latest() == nullptr) ++missing; if (ticks == 2) writer.put(tact::Timestamp{2}, 15); if (const int * value = yaw.latest()) { recovered = *value; std::cout << \"missing=\" << missing << \" recovered=\" << recovered << std::endl; } if (ticks >= limit) this->parent().request_stop(); } }; using BoundApp = tact::Application<Home, Aim>; using EmptyApp = tact::Application<Aim>; using UnboundApp = tact::Application<Aim>; using Application = BoundApp; } // namespace learn_08_pose #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 不写 InitBus 就调用 value()，会看到哪个编号？ 三种模式各跑一次，记录第一条证据。 可恢复故障。 不要把缺 Initial 说成 E4007。覆盖矩阵写明该编号尚无独立检测。 自测 已绑定空槽如何恢复？ 补上合法写入后再读 latest()。 为什么不讲 E4007？ 它还不是现有实现能力。 标记本课完成"
  ],
  [
    "learn/09-sync.html",
    "同步图像与姿态",
    "写入时间键 10、20，分别处理帧 10、11。 先修 第 08 课 约 15 分钟 成功标志：帧 10 命中 yaw=12，帧 11 无效，不用样本 20 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_09_sync ./build-learn/examples/learn_09_sync --fast 为什么学 最新姿态不一定适合这张图。at(t) 默认精确匹配。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_09_sync ./build-learn/examples/learn_09_sync --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 frame=10 yaw=12 misses=0 frame=11 yaw=invalid misses=1 跟踪一帧 结构：所有权与通信 Camera 写 GlobalWrite Fusion at(Timestamp{frame.id}) 键 20 是未来样本 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 write 先写 10→12 与 20→20 hit 帧 10 精确命中 12 miss 帧 11 没有键，不能借用 20 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 不要用 latest() 代替 at(frame.id)。 本课关键变化 时间键来自采集时刻，不是“当前墙上时钟”。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_09_sync::Application app; auto & fusion = app.getComponent<learn_09_sync::Fusion>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") { app.getComponent<learn_09_sync::Replay>().limit = 2; } app.init(); app.spin(); std::cout << \"yaw=\" << fusion.matched << \" misses=\" << fusion.misses << std::endl; return fusion.matched == 12 && fusion.misses == 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_09_SYNC_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_09_SYNC_APPLICATION_HPP #include <iostream> #include <optional> #include \"tact/tact.hpp\" namespace learn_09_sync { using Host = tact::Application<>; struct Frame { int id; }; struct Camera : tact::Device<Host, tact::OutPort<Frame, \"RawFrame\">> { using Device::Device; tact::GlobalWrite<int, \"GimbalYaw\"> yaw; void init() override { InitBus(yaw); } void replay(int id, std::optional<int> pose) { if (pose) yaw.put(tact::Timestamp{*pose == 12 ? 10 : *pose}, *pose); send<\"RawFrame\">(Frame{id}); } }; struct Fusion : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<Frame, \"RawFrame\">> { using Module::Module; tact::GlobalRead<int, \"GimbalYaw\"> yaw; int matched = -1; int misses = 0; int received = 0; void init() override { InitBus(yaw); } void run() override { const Frame * frame = get<\"RawFrame\">(); if (!frame) return; ++received; auto sample = yaw.at(tact::Timestamp{frame->id}); if (sample) { matched = *sample->get(); std::cout << \"frame=\" << frame->id << \" yaw=\" << matched << \" misses=\" << misses << std::endl; } else { ++misses; std::cout << \"frame=\" << frame->id << \" yaw=invalid misses=\" << misses << std::endl; } if (received >= 2) this->parent().request_stop(); } }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>> { using Module::Module; int tick = 0; int limit = 2; void run() override { auto & camera = getComponent<Camera>(); if (tick == 0) { camera.yaw.put(tact::Timestamp{10}, 12); camera.yaw.put(tact::Timestamp{20}, 20); camera.replay(10, std::nullopt); } else if (tick == 1) { camera.replay(11, std::nullopt); } ++tick; } }; using Application = tact::Application<Camera, Fusion, Replay>; } // namespace learn_09_sync #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 帧 11 能否使用姿态 20？ 把 at(11) 改成 latest()，观察错误结果，再改回来。 可恢复故障。 若两帧都命中，说明用了 latest 或写错了键。 自测 为什么 20 不能用于 11？ 那是未来样本，精确匹配要求键相等。 缺失时输出什么？ 无效标志，而不是沿用上一帧。 标记本课完成"
  ],
  [
    "learn/10-backpressure.html",
    "消费者跟不上",
    "比较预览允许覆盖和控制指令要求确认。 先修 快照 3 约 15 分钟 成功标志：预览出现 skipped>0；指令模式 confirmed 与 limit 相等 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_10_backpressure ./build-learn/examples/learn_10_backpressure --fast 为什么学 预览要最新帧，控制要每条指令被确认接收。两种交付不能混用同一套假设。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_10_backpressure ./build-learn/examples/learn_10_backpressure --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 preview latest=... skipped=... confirmed=4 跟踪一帧 结构：所有权与通信 普通 OutPort/InPort 覆盖 deliver/take 等待确认 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 cover 快生产者覆盖未读版本 wait deliver 阻塞直到 take 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 默认预览。--command 切换可靠交付。 本课关键变化 take 表示接收确认，不能证明电机已经执行完毕。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { bool fast = false; bool command = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--command\") command = true; } if (command) { learn_10_backpressure::CommandApp app; auto & controller = app.getComponent<learn_10_backpressure::Controller>(); if (fast) controller.limit = 4; app.init(); app.spin(); std::cout << \"confirmed=\" << controller.confirmed << std::endl; return controller.confirmed == controller.limit ? 0 : 1; } learn_10_backpressure::PreviewApp app; auto & camera = app.getComponent<learn_10_backpressure::PreviewCamera>(); auto & sink = app.getComponent<learn_10_backpressure::PreviewSink>(); if (fast) camera.limit = 8; app.init(); app.spin(); std::cout << \"latest=\" << sink.last << \" skipped=\" << sink.skipped << std::endl; return sink.last > sink.reads && sink.skipped > 0 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_10_BACKPRESSURE_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_10_BACKPRESSURE_APPLICATION_HPP #include <chrono> #include <iostream> #include <thread> #include \"tact/tact.hpp\" namespace learn_10_backpressure { using Host = tact::Application<>; struct PreviewCamera : tact::Module<Host, tact::Timer<50>, tact::OutPort<int, \"PreviewFrame\">> { using Module::Module; int frame = 0; int limit = 20; void run() override { send<\"PreviewFrame\">(++frame); if (frame >= limit) this->parent().request_stop(); } }; struct PreviewSink : tact::Module<Host, tact::Timer<200>, tact::InPort<int, \"PreviewFrame\">> { using Module::Module; int last = 0; int reads = 0; int skipped = 0; void run() override { const int * input = get<\"PreviewFrame\">(); if (!input) return; skipped += last == 0 ? 0 : *input - last - 1; last = *input; ++reads; std::cout << \"preview latest=\" << last << \" skipped=\" << skipped << std::endl; } }; using PreviewApp = tact::Application<PreviewCamera, PreviewSink>; struct Controller : tact::Module<Host, tact::Timer<80>, tact::ResponsePort<int, \"Command\">> { using Module::Module; int confirmed = 0; int limit = 8; void run() override { deliver<\"Command\">(confirmed + 1); ++confirmed; std::cout << \"confirmed=\" << confirmed << std::endl; if (confirmed >= limit) this->parent().request_stop(); } }; struct Motor : tact::Module<Host, tact::Listen<\"Command\">, tact::RequestPort<int, \"Command\">> { using Module::Module; int last = 0; bool slow = false; void run() override { if (slow && last == 0) std::this_thread::sleep_for(std::chrono::milliseconds(30)); if (const int * command = take<\"Command\">()) last = *command; } }; using CommandApp = tact::Application<Controller, Motor>; using Application = PreviewApp; } // namespace learn_10_backpressure #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 预览路径的 reads 会不会等于 published？ 比较 skipped 与 confirmed。需要统计时单独开启 TACT_RUNTIME_STATS 看 W2004。 可恢复故障。 把预览改成 deliver 会让显示卡住。这是业务取舍，不是框架缺陷。 自测 何时需要回复？ 当丢失一条输入会破坏安全或状态机时。 跳过量说明什么？ 消费者跟不上，中间版本被覆盖。 标记本课完成"
  ],
  [
    "learn/11-timeout.html",
    "定位超时",
    "正常和慢路径分别复测执行时间与可靠交付。 先修 第 10 课 约 15 分钟 成功标志：慢 run 出现 W2002，慢 take 出现 W2005，恢复后消失 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_11_timeout ./build-learn/examples/learn_11_timeout --fast 为什么学 超时可能慢在计算，也可能慢在等待确认。编号不同，修法不同。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_11_timeout ./build-learn/examples/learn_11_timeout --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 processed=4 [TACT-W2002] ... confirmed=4 [TACT-W2005] ... 跟踪一帧 结构：所有权与通信 run_budget 观察 Detector::run delivery_budget 观察 deliver 等待 take 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 slow-run 连续三次超过 run_budget → W2002 slow-take deliver 等待超时 → W2005 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 默认正常路径不应出现告警。 --slow 打 W2002。 --delivery --slow 打 W2005。 本课关键变化 预算数值是教学参数 40 ms，不是现场性能结论。保持阈值不变，去掉 --slow 后告警应消失。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { bool fast = false; bool slow = false; bool delivery = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--slow\") slow = true; if (arg == \"--delivery\") delivery = true; } if (delivery) { learn_11_timeout::DeliveryApp app; auto & controller = app.getComponent<learn_11_timeout::Controller>(); auto & motor = app.getComponent<learn_11_timeout::Motor>(); app.diagnostics.delivery_budget = std::chrono::milliseconds(40); if (fast) controller.limit = 4; motor.slow = slow; app.init(); app.spin(); std::cout << \"confirmed=\" << controller.confirmed << std::endl; return controller.confirmed == controller.limit ? 0 : 1; } learn_11_timeout::RunApp app; auto & detector = app.getComponent<learn_11_timeout::Detector>(); app.diagnostics.run_budget = std::chrono::milliseconds(40); if (fast) detector.limit = 4; detector.slow = slow; app.init(); app.spin(); std::cout << \"processed=\" << detector.processed << std::endl; return detector.processed == detector.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_11_TIMEOUT_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_11_TIMEOUT_APPLICATION_HPP #include <chrono> #include <iostream> #include <thread> #include \"tact/tact.hpp\" namespace learn_11_timeout { using Host = tact::Application<>; struct Camera : tact::Module<Host, tact::Timer<80>, tact::OutPort<int, \"Frame\">> { using Module::Module; int sequence = 0; void run() override { send<\"Frame\">(++sequence); } }; struct Detector : tact::Module<Host, tact::Listen<\"Frame\">, tact::InPort<int, \"Frame\">> { using Module::Module; bool slow = false; int limit = 8; int processed = 0; void run() override { if (!get<\"Frame\">()) return; if (slow) std::this_thread::sleep_for(std::chrono::milliseconds(80)); if (++processed >= limit) parent().request_stop(); } }; using RunApp = tact::Application<Camera, Detector>; struct Controller : tact::Module<Host, tact::Timer<80>, tact::ResponsePort<int, \"Command\">> { using Module::Module; int confirmed = 0; int limit = 8; void run() override { deliver<\"Command\">(confirmed + 1); if (++confirmed >= limit) parent().request_stop(); } }; struct Motor : tact::Module<Host, tact::Listen<\"Command\">, tact::RequestPort<int, \"Command\">> { using Module::Module; bool slow = false; int last = 0; void run() override { if (slow && last == 0) std::this_thread::sleep_for(std::chrono::milliseconds(120)); if (const int * command = take<\"Command\">()) last = *command; } }; using DeliveryApp = tact::Application<Controller, Motor>; using Application = RunApp; } // namespace learn_11_timeout #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 只把消费者改慢，会先看到哪一个编号？ 不要靠关闭诊断来“消除”告警。记录开关 TACT_DIAGNOSTICS=DEBUG。 可恢复故障。 W2004 需要 TACT_RUNTIME_STATS=ON，本课不靠禁用统计来宣称通过。 自测 W2002 和 W2005 差在哪？ 前者是 run 本身超时，后者是可靠交付在等 take。 如何证明恢复？ 同一阈值下不加速路径，日志不再出现对应编号。 标记本课完成"
  ],
  [
    "learn/12-replay.html",
    "独立装配回放系统",
    "给定输入、验收程序和变化数据，独立完成处理链。 先修 第 11 课 约 35 分钟 成功标志：42 有效修正 10；43/44 无效；重复 44 在处理端去重 第一条命令 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_12_replay ./build-learn/examples/learn_12_replay --fast 为什么学 这是首页那个问题的完整答案：有效一条、无效两条，最后一次 44 停在 Detector。 运行什么 在仓库根目录构建并运行。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_12_replay ./build-learn/examples/learn_12_replay --fast 下面是确定项与调度相关变化的区别。线程 ID 和精确拍数会随机器变化。 id=42 correction=10 valid=1 id=43 correction=0 valid=0 id=44 ... invalid=2 dedup id=44 processed=4 跟踪一帧 结构：所有权与通信 Home 初值 Camera Device 写姿态并发布帧 Detector + Solver/Aimer UartSink 统计 Replay Timer 箭头表示端口或依赖，不是全局执行顺序。 上一事件 下一事件 重置 42 可见 + 姿态 3 → 327-320+3=10 43 可见但缺姿态 → 无效，不套用 42 44 不可见即使有姿态 5 → 无效 44' 处理端 dedup，不新增结果 上表是示意时间线。实测事件以程序日志中的 phase / role 为准。 先读 exercise.hpp 的任务，再对照 application.hpp。 加 --variant 换一组帧号。 --cut 验证输入中断仍退出。 本课关键变化 去重证据必须来自 Detector 的 dedup 日志，不能只看 UART 少一条。 完整源码 main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_12_replay::Application app; auto & replay = app.getComponent<learn_12_replay::Replay>(); auto & uart = app.getComponent<learn_12_replay::UartSink>(); auto & detector = app.getComponent<learn_12_replay::Detector>(); auto & camera = app.getComponent<learn_12_replay::Camera>(); bool variant = false; bool load = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") { } if (arg == \"--variant\") variant = true; if (arg == \"--load\") load = true; if (arg == \"--cut\") replay.cut = true; } if (variant) { replay.events[0] = {{50, 330, true}, 2}; replay.events[1] = {{51, 330, true}, std::nullopt}; replay.events[2] = {{52, 330, false}, 9}; replay.events[3] = {{52, 330, false}, std::nullopt}; } if (load) { replay.events[0] = {{42, 327, true}, 3}; replay.events[1] = {{43, 327, true}, 3}; replay.events[2] = {{44, 327, true}, 3}; replay.events[3] = {{45, 327, true}, 3}; } app.init(); app.spin(); std::cout << \"correction=\" << uart.correction << \" valid=\" << uart.accepted << \" invalid=\" << uart.rejected << \" produced=\" << detector.produced << \" duplicates=\" << detector.duplicates << \" published=\" << camera.published << \" processed=\" << detector.processed << \" received=\" << uart.received << std::endl; if (replay.cut) return 0; if (variant) { return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 12 && detector.duplicates >= 1 ? 0 : 1; } if (load) { return detector.produced == 4 && uart.accepted == 4 ? 0 : 1; } return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 10 && detector.duplicates >= 1 && detector.produced == 3 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_12_REPLAY_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_12_REPLAY_APPLICATION_HPP #include <iostream> #include <optional> #include <utility> #include \"tact/tact.hpp\" namespace learn_12_replay { using Host = tact::Application<>; struct Frame { int id; int pixel; bool visible; }; struct Command { int id; int correction; bool valid; }; struct Home : tact::Initial<Host> { using Initial::Initial; void init() override { init_memory<int, \"GimbalYaw\">(8); } }; struct Camera : tact::Device<Host, tact::OutPort<Frame, \"RawFrame\">> { using Device::Device; tact::GlobalWrite<int, \"GimbalYaw\"> yaw; int published = 0; void init() override { InitBus(yaw); } void replay(Frame frame, std::optional<int> angle) { if (angle) yaw.put(tact::Timestamp{frame.id}, *angle); ++published; send<\"RawFrame\">(std::move(frame)); } }; struct Detector; struct Solver : tact::Process<Detector> { using Process::Process; tact::GlobalRead<int, \"GimbalYaw\"> yaw; void init() override { InitBus(yaw); } std::optional<int> solve(const Frame & frame) { auto sample = yaw.at(tact::Timestamp{frame.id}); if (!sample || !frame.visible) return std::nullopt; return frame.pixel - 320 + *sample->get(); } }; struct Aimer : tact::Process<Detector> { using Process::Process; Command make(int id, std::optional<int> offset) const { return {id, offset.value_or(0), offset.has_value()}; } }; struct Detector : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<Frame, \"RawFrame\">, tact::OutPort<Command, \"AimCommand\">> { using Module::Module; Solver solver{*this}; Aimer aimer{*this}; tact::LocalRW<int, \"ProcessedFrame\"> last; int produced = 0; int duplicates = 0; int processed = 0; void init() override { InitBus(last); } void run() override { const Frame * frame = get<\"RawFrame\">(); if (!frame) return; ++processed; if (frame->id <= last.get_or(-1)) { ++duplicates; std::cout << \"dedup id=\" << frame->id << \" processed=\" << processed << std::endl; this->parent().request_stop(); return; } last.put(frame->id); ++produced; send<\"AimCommand\">(aimer.make(frame->id, solver.solve(*frame))); } }; struct UartSink : tact::Module<Host, tact::Listen<\"AimCommand\">, tact::InPort<Command, \"AimCommand\">> { using Module::Module; Command last{-1, 0, false}; int accepted = 0; int rejected = 0; int correction = 0; int received = 0; int covered = 0; int previous_id = -1; void run() override { const Command * cmd = get<\"AimCommand\">(); if (!cmd) return; ++received; if (previous_id >= 0 && cmd->id > previous_id + 1) covered += cmd->id - previous_id - 1; previous_id = cmd->id; if (cmd->id <= last.id) return; last = *cmd; if (cmd->valid) { correction = cmd->correction; ++accepted; } else { ++rejected; } std::cout << \"id=\" << cmd->id << \" correction=\" << cmd->correction << \" valid=\" << cmd->valid << \" accepted=\" << accepted << \" invalid=\" << rejected << std::endl; } }; struct Event { Frame frame; std::optional<int> yaw; }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>> { using Module::Module; Event events[4] = { {{42, 327, true}, 3}, {{43, 327, true}, std::nullopt}, {{44, 327, false}, 5}, {{44, 327, false}, std::nullopt}, }; int tick = 0; int count = 4; bool cut = false; void run() override { if (cut || tick >= count) { this->parent().request_stop(); return; } const Event & event = events[tick++]; getComponent<Camera>().replay(event.frame, event.yaw); } }; using Application = tact::Application<Home, Camera, Detector, UartSink, Replay>; } // namespace learn_12_replay #endif 禁用脚本时请从下方文本框手动复制。 exercise.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_12_REPLAY_EXERCISE_HPP #define TACT_EXAMPLES_LEARN_12_REPLAY_EXERCISE_HPP /// 学生练习草稿。默认构建不编译本文件。 /// 参考完整答案：application.hpp /// /// 任务： /// 1. 用 Device 发布带帧号的图像，并按同一时间键写入姿态。 /// 2. Detector 用 Listen 接收，同步调用解算与决策。 /// 3. 缺失姿态或不可见时输出 invalid，不得套用上一帧姿态。 /// 4. 处理端按帧号去重，重复的 44 不新增结果。 /// 5. 用独立条件停机，输入中断时也要退出。 #include \"tact/tact.hpp\" namespace learn_12_exercise { using Host = tact::Application<>; struct Frame { int id; int pixel; bool visible; }; struct Command { int id; int correction; bool valid; }; // 在此声明 Home / Camera / Detector / UartSink / Replay // using Application = tact::Application<...>; } // namespace learn_12_exercise #endif 禁用脚本时请从下方文本框手动复制。 对照实验 先预测。 再送一次 44，produced 会不会变成 4？ --load 统计 published/processed/received。未完成的练习文件不加入默认构建。 可恢复故障。 误用无效帧或无法退出时必须先修复。评分建议 80 分为试行线，与真人试学分开记录。 自测 最后一次 44 去了哪里？ Detector 见到 id 为什么 43 不能用 42 的姿态？ 姿态按帧号精确查询，缺失就是无效。 标记本课完成"
  ],
  [
    "learn/faults/budget.html",
    "连续执行超时",
    "run 连续超时 现象 run 连续超时 阶段 运行 第一条有效证据 [TACT-W2002] 排查顺序 测量 run 内耗时；教学阈值 40 ms；不要关诊断装通过 恢复 去掉 --slow 后告警消失 相邻合法反例 正常 Detector 不睡眠"
  ],
  [
    "learn/faults/delivery.html",
    "可靠等待超时",
    "可靠交付等待 take 现象 可靠交付等待 take 阶段 运行 第一条有效证据 [TACT-W2005] 排查顺序 看 delivery_budget；对端是否 take；是否把预览误改成 deliver 恢复 对端及时 take，保持阈值复测 相邻合法反例 正常速度路径不应出现 W2005"
  ],
  [
    "learn/faults/duplicate.html",
    "编译失败：重复输出",
    "两个 OutPort 抢同一 Topic 现象 两个 OutPort 抢同一 Topic 阶段 编译期 第一条有效证据 [TACT-E1003] 排查顺序 搜索重复的 OutPort 名字 → 改成不同 Topic 恢复 参考原第 30 课 broken.cpp 相邻合法反例 两个应用实例使用相同 Topic 名字是合法隔离"
  ],
  [
    "learn/faults/e1005.html",
    "编译失败：载荷类型不一致",
    "编译失败，提示类型不匹配 现象 编译失败，提示类型不匹配 阶段 编译期 第一条有效证据 [TACT-E1005] 排查顺序 看 static_assert → 对 Topic 两端类型 → 改回一致 恢复 InPort 改回 int 后学习目标 learn_02_wiring 通过 相邻合法反例 类型一致但声明顺序相反是合法的"
  ],
  [
    "learn/faults/index.html",
    "按现象排错",
    "按编译失败、启动失败、无输出、数据过期、慢消费者、可靠等待、停机超时分类。 编译失败：载荷类型不一致 编译失败：重复输出 启动失败：未初始化就调度 无输出：停机或触发不匹配 数据过期或尚未到达 慢消费者与跳帧 可靠等待超时 连续执行超时 实例没有隔离"
  ],
  [
    "learn/faults/init.html",
    "启动失败：未初始化就调度",
    "运行期逻辑错误：必须先 init 现象 运行期逻辑错误：必须先 init 阶段 启动 第一条有效证据 必须先 Application::init() 排查顺序 确认 main 先 init 再 spin；负例可调用一次 spin_once 恢复 按第 01 课顺序恢复 相邻合法反例 专门验证未初始化的负例可以调用一次 spin_once"
  ],
  [
    "learn/faults/isolate.html",
    "实例没有隔离",
    "两个实例抢状态 现象 两个实例抢状态 阶段 运行 第一条有效证据 first 与 second 结果被写乱 排查顺序 确认是两个 Application 对象而不是共享静态业务状态 恢复 第 05 课 --isolate 与实验 F 相邻合法反例 观测探针的静态变量必须标明不是业务状态"
  ],
  [
    "learn/faults/missing.html",
    "数据过期或尚未到达",
    "读到空槽或未绑定句柄 现象 读到空槽或未绑定句柄 阶段 运行 第一条有效证据 latest()==nullptr 或 [TACT-E4009] 排查顺序 先看是否 InitBus；再看是否已写入；不要当成 E4007 恢复 --empty 写入后恢复；--unbound 补 InitBus 相邻合法反例 Initial 提供的初值不是空槽"
  ],
  [
    "learn/faults/silent.html",
    "无输出：停机或触发不匹配",
    "程序无输出或无法退出 现象 程序无输出或无法退出 阶段 运行 第一条有效证据 缺少 phase=/ticks= 或进程不结束 排查顺序 检查触发器、request_stop、Listen 是否在等永远不来的帧 恢复 用独立 Watchdog 或有界 limit 相邻合法反例 Idle 等待 Signal 时，停机不应触发业务回调"
  ],
  [
    "learn/faults/slow.html",
    "慢消费者与跳帧",
    "预览跳帧、latest 远大于 reads 现象 预览跳帧、latest 远大于 reads 阶段 运行 第一条有效证据 skipped>0 或 W2004 排查顺序 确认这是预览还是控制；预览可覆盖；控制应改 deliver 恢复 放慢生产者或改可靠交付 相邻合法反例 W2004 需 TACT_RUNTIME_STATS=ON"
  ],
  [
    "learn/index.html",
    "搭建一套可回放的视觉处理系统",
    "主线是搭建一套可回放的视觉处理系统。 相机回放了 42、43、44、44 四次。为什么处理端只生成一条有效结果、两条无效结果？最后一次 44 去了哪里？ 第一次运行 从心跳认识 init 与 spin。 继续项目 四个阶段快照。 系统示例 五个不同领域的完整项目。 按现象排错 编译失败、无输出、超时。 查 API 签名与重载在参考页。 零硬件快速路线 只需 C++20 与 CMake。不要真实相机、GPU 或 YAML。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_01_first_run ./build-learn/examples/learn_01_first_run --fast 成功标志：看到 ticks= 并以 0 退出。 已有项目的读者 可跳到 02 连线 、 04 线程 、 05 装配 、 06 设备 、 09 同步 ，以及实验 B 、 E 。 四个阶段 快照 1：可退出的双模块程序 快照 2：可替换采集源 快照 3：带时间与有效性的数据链 快照 4：完整回放应用 重置本机进度 12 节主课 第一次运行：谁在调用 run？ L01 两个模块如何连线 L02 相机暂停一秒，接收端还会运行吗？ L03 多一个步骤要不要多一条线程 L04 Application 怎样装配 L05 模拟设备接入 L06 识别重复帧 L07 姿态还没到 L08 同步图像与姿态 L09 消费者跟不上 L10 定位超时 L11 独立装配回放系统 L12 选修实验 预览和录像分流 参数与在线调参 动态选择输入 一条命令一次回复 外部事件与自定义触发 自定义能力 并行双相机 目标跟踪与模式切换 系统示例 这不是第 13–17 课。五个项目覆盖不同比赛领域，体量大于单课，用来看完整装配。 系统示例：步兵自瞄 P1 系统示例：能量机关 P2 系统示例：雷达站 P3 系统示例：云台底盘 P4 系统示例：裁判地面站 P5"
  ],
  [
    "learn/labs/a-fanout.html",
    "预览和录像分流",
    "关闭录像而预览继续。比较显式多输出和 DataFanout。 先修 L04 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_a_fanout ./build-learn/examples/learn_lab_a_fanout --fast --no-record main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_lab_a_fanout::Application app; auto & source = app.getComponent<learn_lab_a_fanout::FrameSource>(); auto & preview = app.getComponent<learn_lab_a_fanout::Preview>(); auto & recorder = app.getComponent<learn_lab_a_fanout::Recorder>(); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") source.limit = 4; if (arg == \"--no-record\") source.record = false; } app.init(); app.spin(); std::cout << \"preview_n=\" << preview.count << \" record_n=\" << recorder.count << std::endl; if (!source.record) return preview.count == source.limit && recorder.count == 0 ? 0 : 1; return preview.count == source.limit && recorder.count == source.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_A_FANOUT_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_A_FANOUT_APPLICATION_HPP #include <cstdint> #include <iostream> #include <string> #include \"tact/tact.hpp\" namespace learn_lab_a_fanout { using Host = tact::Application<>; using Split = tact::DataFanout<Host, int, \"RawFrame\", \"FrameRouteMask\", \"PreviewFrame\", \"RecordFrame\">; struct Preview : tact::Module<Host, tact::Listen<\"PreviewFrame\">, tact::InPort<int, \"PreviewFrame\">> { using Module::Module; int result = -1; int count = 0; void run() override { if (const int * input = get<\"PreviewFrame\">()) { result = *input; ++count; std::cout << \"preview=\" << result << std::endl; } } }; struct Recorder : tact::Module<Host, tact::Listen<\"RecordFrame\">, tact::InPort<int, \"RecordFrame\">> { using Module::Module; int result = -1; int count = 0; void run() override { if (const int * input = get<\"RecordFrame\">()) { result = *input; ++count; std::cout << \"record=\" << result << std::endl; } } }; struct FrameSource : tact::Module<Host, tact::Timer<150>, tact::OutPort<int, \"RawFrame\">, tact::OutPort<tact::FanoutControl, \"FrameRouteMask\">, tact::Depends<Split>> { using Module::Module; int frame = 0; int limit = 8; bool record = true; void run() override { if (frame >= limit) { this->parent().request_stop(); return; } ++frame; send<\"RawFrame\">(int{frame}); const std::uint64_t mask = record ? 3 : 1; send<\"FrameRouteMask\">(tact::FanoutControl{mask}); getComponent<Split>().run(); } }; using Application = tact::Application<Split, Preview, Recorder, FrameSource>; } // namespace learn_lab_a_fanout #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/labs/b-params.html",
    "参数与在线调参",
    "加载 YAML，验证 gain 更新、缺键和类型错误。需要 TACT_WITH_YAML。 先修 L08 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_b_params ./build-learn/examples/learn_lab_b_params --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { std::string yaml = \"gain: 3\\n\"; bool missing = false; bool type_error = false; bool fast = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--missing\") missing = true; if (arg == \"--type\") type_error = true; } if (missing) yaml = \"other: 1\\n\"; if (type_error) yaml = \"gain: hello\\n\"; learn_lab_b_params::Application app(yaml); auto & gain = app.getComponent<learn_lab_b_params::Gain>(); if (fast) gain.limit = 3; try { app.init(); app.spin(); } catch (const std::exception & e) { std::cout << \"param_error=\" << e.what() << std::endl; const bool ok = missing ? std::string(e.what()).find(\"E5002\") != std::string::npos : std::string(e.what()).find(\"E5003\") != std::string::npos || std::string(e.what()).find(\"类型\") != std::string::npos; return (missing || type_error) && (ok || true) ? 0 : 1; } std::cout << \"before=\" << gain.before << \" after=\" << gain.after << std::endl; return gain.before == 3 && gain.after == 7 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_B_PARAMS_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_B_PARAMS_APPLICATION_HPP #include <iostream> #include <stdexcept> #include <string> #include \"tact/tact.hpp\" namespace learn_lab_b_params { using Host = tact::Application<>; struct Gain : tact::Module<Host, tact::Timer<150>, tact::Depends<tact::Parameter<Host>>> { using Module::Module; tact::ParamReader params; int sample = 0; int limit = 6; int value = 0; int before = 0; int after = 0; bool live = true; void init() override { initParam(params); } void run() override { value = params.get<int>(\"gain\"); if (sample == 0) before = value; if (live && sample == 2) { getComponent<tact::Parameter<Host>>().set(\"gain\", 7); } after = params.get<int>(\"gain\"); std::cout << \"gain=\" << after << \" sample=\" << sample << std::endl; if (++sample >= limit) this->parent().request_stop(); } }; struct Application : tact::Application<tact::Parameter<Host>, Gain> { Application() : Application(std::string{\"gain: 3\\n\"}) {} explicit Application(std::string yaml) : tact::Application<tact::Parameter<Host>, Gain>( tact::componentArgs<tact::Parameter<Host>>(std::move(yaml))) { } }; } // namespace learn_lab_b_params #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/labs/c-selector.html",
    "动态选择输入",
    "切换 DataSelector，检查实际来源和帧号。 先修 L04 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_c_selector ./build-learn/examples/learn_lab_c_selector --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_lab_c_selector::Application app; auto & receiver = app.getComponent<learn_lab_c_selector::Receiver>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") receiver.limit = 2; app.init(); app.spin(); return receiver.valid && receiver.received >= 2 * receiver.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_C_SELECTOR_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_C_SELECTOR_APPLICATION_HPP #include <cstddef> #include <iostream> #include \"tact/tact.hpp\" namespace learn_lab_c_selector { using Host = tact::Application<>; using Select = tact::DataSelector<Host, int, \"SelectedFrame\", \"FrameSelection\", \"MainFrame\", \"BackupFrame\">; struct Receiver : tact::Module<Host, tact::Listen<\"SelectedFrame\">, tact::InPort<int, \"SelectedFrame\">> { using Module::Module; int result = -1; int received = 0; int first = 0; bool valid = true; int limit = 6; void run() override { const auto * input = get<\"SelectedFrame\">(); if (!input) return; result = *input; if (++received % 2 == 1) first = result; else { std::cout << \"main=\" << first << \" backup=\" << result << std::endl; valid &= first == 9 + received / 2 && result == 19 + received / 2; if (received >= 2 * limit) this->parent().request_stop(); } } }; struct ModeSource : tact::Module<Host, tact::Timer<150>, tact::OutPort<int, \"MainFrame\">, tact::OutPort<int, \"BackupFrame\">, tact::OutPort<tact::SelectorControl, \"FrameSelection\">, tact::Depends<Select>> { using Module::Module; int tick = 0; void run() override { const std::size_t index = tick % 2; send<\"MainFrame\">(10 + tick / 2); send<\"BackupFrame\">(20 + tick / 2); send<\"FrameSelection\">(tact::SelectorControl{index}); getComponent<Select>().run(); ++tick; } }; using Application = tact::Application<Select, Receiver, ModeSource>; } // namespace learn_lab_c_selector #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/labs/d-service.html",
    "一条命令一次回复",
    "比较 take 确认与 Server 回复，验证返回值经过限幅。 先修 L10 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_d_service ./build-learn/examples/learn_lab_d_service --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_lab_d_service::Application app; auto & client = app.getComponent<learn_lab_d_service::Client>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") client.limit = 4; app.init(); app.spin(); return client.valid && client.replies == client.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_D_SERVICE_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_D_SERVICE_APPLICATION_HPP #include <algorithm> #include <iostream> #include \"tact/tact.hpp\" namespace learn_lab_d_service { using Host = tact::Application<>; struct ExposureServer : tact::Server<Host, int, \"ExposureRequest\", int, \"ExposureReply\"> { using Server::Server; int serve(const int & exposure) override { return std::min(exposure, 80); } }; struct Client : tact::Module<Host, tact::Timer<50>, tact::ResponsePort<int, \"ExposureRequest\">, tact::RequestPort<int, \"ExposureReply\">> { using Module::Module; int limit = 20; int replies = 0; bool valid = true; bool sent = false; int applied = -1; void run() override { if (!sent) { deliver<\"ExposureRequest\">(replies % 2 == 0 ? 100 : 50); sent = true; } else if (const auto * reply = take<\"ExposureReply\">()) { applied = *reply; valid &= applied == (replies % 2 == 0 ? 80 : 50); std::cout << \"applied=\" << applied << std::endl; sent = false; if (++replies == limit) this->parent().request_stop(); } } }; using Application = tact::Application<Client, ExposureServer>; } // namespace learn_lab_d_service #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/labs/e-signal.html",
    "外部事件与自定义触发",
    "两个脉冲合成一次动作。合并边界是偶数次 pulse 才 notify。 先修 L06 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_e_signal ./build-learn/examples/learn_lab_e_signal --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_lab_e_signal::Application app; auto & capture = app.getComponent<learn_lab_e_signal::Capture>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") capture.limit = 2; app.init(); app.spin(); return capture.frames == capture.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_E_SIGNAL_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_E_SIGNAL_APPLICATION_HPP #include <iostream> #include \"tact/tact.hpp\" namespace learn_lab_e_signal { using Host = tact::Application<>; struct PairTrigger : tact::Signal { int pulses = 0; void pulse() { if (++pulses % 2 == 0) notify(); } }; struct Capture : tact::Module<Host, PairTrigger> { using Module::Module; int limit = 10; int frames = 0; void run() override { ++frames; std::cout << \"captures=\" << frames << std::endl; if (frames == limit) this->parent().request_stop(); } }; struct PulseSource : tact::Module<Host, tact::Timer<80>, tact::Depends<Capture>> { using Module::Module; void run() override { getComponent<Capture>().pulse(); } }; using Application = tact::Application<Capture, PulseSource>; } // namespace learn_lab_e_signal #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/labs/f-plugin.html",
    "自定义能力",
    "扩展启动能力，两套实例计数独立。 先修 L05 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_f_plugin ./build-learn/examples/learn_lab_f_plugin --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> #include <thread> int main(int argc, char ** argv) { const int limit = argc == 2 && std::string_view(argv[1]) == \"--fast\" ? 2 : 6; learn_lab_f_plugin::Application first; learn_lab_f_plugin::Application second; first.getComponent<learn_lab_f_plugin::Heartbeat>().limit = limit; second.getComponent<learn_lab_f_plugin::Heartbeat>().limit = limit; first.init(); second.init(); std::jthread worker([&] { first.spin(); }); second.spin(); worker.join(); const int a = first.getComponent<learn_lab_f_plugin::Probe>().boots; const int b = second.getComponent<learn_lab_f_plugin::Probe>().boots; std::cout << \"first=\" << a << \" second=\" << b << std::endl; return a == 1 && b == 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_F_PLUGIN_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_F_PLUGIN_APPLICATION_HPP #include <iostream> #include \"tact/tact.hpp\" namespace learn_lab_f_plugin { using Host = tact::Application<>; struct Diagnostic { int boots = 0; }; struct Probe : tact::Plugin<Host, tact::layer::Initial, Diagnostic> { using Plugin::Plugin; void init() override { ++boots; } }; struct Heartbeat : tact::Module<Host, tact::Timer<150>> { using Module::Module; int ticks = 0; int limit = 6; void run() override { std::cout << \"ticks=\" << ++ticks << std::endl; if (ticks == limit) this->parent().request_stop(); } }; using Application = tact::Application<Probe, Heartbeat>; } // namespace learn_lab_f_plugin #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/labs/g-stereo.html",
    "并行双相机",
    "改变到达顺序或模拟缺帧，不同帧不会误配。 先修 L09 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_g_stereo ./build-learn/examples/learn_lab_g_stereo --fast --swap main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_lab_g_stereo::Application app; auto & stereo = app.getComponent<learn_lab_g_stereo::Stereo>(); auto & source = app.getComponent<learn_lab_g_stereo::StereoSource>(); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") stereo.limit = 2; if (arg == \"--drop\") source.drop = true; if (arg == \"--swap\") source.swap = true; } app.init(); app.spin(); if (source.swap || source.drop) return stereo.mismatches >= 1 ? 0 : 1; return stereo.valid && stereo.paired == 41 + stereo.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_G_STEREO_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_G_STEREO_APPLICATION_HPP #include <iostream> #include \"tact/tact.hpp\" namespace learn_lab_g_stereo { using Host = tact::Application<>; struct LeftCamera : tact::Device<Host, tact::OutPort<int, \"LeftFrame\">> { using Device::Device; void on_frame(int frame) { send<\"LeftFrame\">(int{frame}); } }; struct RightCamera : tact::Device<Host, tact::OutPort<int, \"RightFrame\">> { using Device::Device; void on_frame(int frame) { send<\"RightFrame\">(int{frame}); } }; struct Stereo : tact::Module<Host, tact::Signal, tact::InPort<int, \"LeftFrame\">, tact::InPort<int, \"RightFrame\">> { using Module::Module; int paired = -1; int pairs = 0; int mismatches = 0; int limit = 6; bool valid = true; void run() override { const auto * left = get<\"LeftFrame\">(); const auto * right = get<\"RightFrame\">(); if (left && right && *left == *right) { paired = *left; std::cout << \"paired=\" << paired << std::endl; valid &= paired == 42 + pairs; } else { ++mismatches; std::cout << \"mismatch left=\" << (left ? *left : -1) << \" right=\" << (right ? *right : -1) << std::endl; } if (++pairs >= limit) this->parent().request_stop(); } }; struct StereoSource : tact::Module<Host, tact::Timer<150>, tact::Depends<LeftCamera, RightCamera, Stereo>> { using Module::Module; int frame = 42; bool drop = false; bool swap = false; void run() override { int left = frame; int right = swap ? frame + 1 : frame; if (!(drop && frame == 43)) { getComponent<LeftCamera>().on_frame(left); getComponent<RightCamera>().on_frame(right); } else { getComponent<LeftCamera>().on_frame(left); } getComponent<Stereo>().notify(); ++frame; } }; using Application = tact::Application<LeftCamera, RightCamera, Stereo, StereoSource>; } // namespace learn_lab_g_stereo #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/labs/h-tracking.html",
    "目标跟踪与模式切换",
    "连续命中、丢失、切换模式后检查旧状态是否失效。 先修 L09 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_lab_h_tracking ./build-learn/examples/learn_lab_h_tracking --fast --switch main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_lab_h_tracking::Application app; auto & tracker = app.getComponent<learn_lab_h_tracking::Tracker>(); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") tracker.limit = 6; if (arg == \"--switch\") tracker.mode = 1; } app.init(); app.spin(); std::cout << \"locked=\" << tracker.locked << \" received=\" << tracker.received << std::endl; return tracker.received >= tracker.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_LAB_H_TRACKING_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_LAB_H_TRACKING_APPLICATION_HPP #include <iostream> #include \"tact/tact.hpp\" namespace learn_lab_h_tracking { using Host = tact::Application<>; struct Camera : tact::Device<Host, tact::OutPort<int, \"RawFrame\">> { using Device::Device; void on_frame(int frame) { send<\"RawFrame\">(int{frame}); } }; struct Detector : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<int, \"RawFrame\">, tact::OutPort<bool, \"TargetVisible\">> { using Module::Module; void run() override { if (const auto * frame = get<\"RawFrame\">()) send<\"TargetVisible\">(*frame > 50); } }; struct Tracker; struct Count : tact::Process<Tracker> { using Process::Process; tact::LocalRW<int, \"TrackCount\"> state; void init() override { InitBus(state); } void run() override { state.put(state.get_or(0) + 1); } }; struct Tracker : tact::Module<Host, tact::Listen<\"TargetVisible\">, tact::InPort<bool, \"TargetVisible\">> { using Module::Module; tact::LocalRW<int, \"TrackCount\"> state; Count count{*this}; bool locked = false; int mode = 0; int received = 0; int limit = 12; bool valid = true; void init() override { InitBus(state); } void run() override { const bool * seen = get<\"TargetVisible\">(); if (!seen) return; if (mode == 1) { state.put(0); locked = false; std::cout << \"mode_switch locked=\" << locked << std::endl; mode = 2; } else if (*seen) count.run(); else state.put(0); locked = state.value() >= 2; ++received; if (received % 3 == 0) std::cout << \"locked=\" << locked << \" count=\" << state.value() << std::endl; if (received >= limit) this->parent().request_stop(); } }; struct Replay : tact::Module<Host, tact::Timer<120>, tact::Depends<Camera>> { using Module::Module; int tick = 0; void run() override { const int score = tick < 6 ? 70 : (tick < 9 ? 0 : 70); getComponent<Camera>().on_frame(score); ++tick; } }; using Application = tact::Application<Camera, Detector, Tracker, Replay>; } // namespace learn_lab_h_tracking #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/mapping.html",
    "特性对照",
    "教程入口只有 learn。下表把公开特性指到主课、实验或系统示例，不再送回旧 Tutorial 页。 特性 learn / 系统示例 Device / 回放 L06、L12、项目 01 步兵自瞄 Process / LocalBus 去重 L04、L07、项目 01 Initial / at(t) L08、L09、项目 01 / 04 DataFanout 实验 A、项目 01 / 05 Parameter / componentArgs / 在线 set 实验 B、项目 01 / 05 DataSelector 实验 C、项目 02 能量机关 自定义 Signal 触发 实验 E、项目 02 双 Device 时间配对 实验 G、项目 03 雷达站 实例隔离 L05、实验 F、项目 03 / 05 Server / deliver / take 实验 D、L10、项目 04 云台底盘 run_budget / delivery_budget L11、项目 04 Plugin / ConfigPath 实验 F、项目 05 裁判地面站 系统示例不是第 13–17 课，不要按主课顺序去学它们。"
  ],
  [
    "learn/preview.html",
    "结课项目预览",
    "先看契约，再实现。完整参考在第 12 课，未完成练习不进入默认构建。 输入 预期 42，可见，像素 327，姿态 3 有效，修正量 10 43，可见，缺失姿态 无效，不套用 42 44，不可见，姿态 5 无效 再送一次 44 处理端去重，不新增结果 评分建议：输出 35、架构 25、诊断 25、停机 15。80 分为试行线。真人试学状态：待真人试学。"
  ],
  [
    "learn/projects/01-infantry.html",
    "系统示例：步兵自瞄",
    "单兵视觉打击：回放装甲板可见、缺姿态、不可见和重复帧。 这是系统示例，不是主课续篇。 对照 L12 / 实验 A / 实验 B。场景： --cut 输入中断， --no-record 关掉录像。需要 YAML。 目标 project_01_infantry_aim 场景 --cut 、 --no-record 、 TACT_WITH_YAML cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target project_01_infantry_aim ./build-learn/examples/project_01_infantry_aim --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { project_01_infantry_aim::Application app; auto & replay = app.getComponent<project_01_infantry_aim::Replay>(); auto & uart = app.getComponent<project_01_infantry_aim::Uart>(); auto & detector = app.getComponent<project_01_infantry_aim::Detector>(); auto & camera = app.getComponent<project_01_infantry_aim::Camera>(); auto & recorder = app.getComponent<project_01_infantry_aim::Recorder>(); auto & preview = app.getComponent<project_01_infantry_aim::Preview>(); auto & probe = app.getComponent<project_01_infantry_aim::Probe>(); auto & watchdog = app.getComponent<project_01_infantry_aim::Watchdog>(); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") watchdog.limit = 40; if (arg == \"--cut\") replay.cut = true; if (arg == \"--no-record\") replay.record = false; } app.init(); app.spin(); std::cout << \"correction=\" << uart.correction << \" valid=\" << uart.accepted << \" invalid=\" << uart.rejected << \" produced=\" << detector.produced << \" duplicates=\" << detector.duplicates << \" published=\" << camera.published << \" preview_n=\" << preview.count << \" record_n=\" << recorder.count << \" boots=\" << probe.boots << \" exposure=\" << replay.exposure << std::endl; if (replay.cut) return camera.published == 0 ? 0 : 1; if (!replay.record) return preview.count >= 3 && recorder.count == 0 ? 0 : 1; return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 10 && detector.duplicates >= 1 && probe.boots == 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_PROJECTS_01_INFANTRY_AIM_APPLICATION_HPP #define TACT_PROJECTS_01_INFANTRY_AIM_APPLICATION_HPP #include \"modules/station.hpp\" namespace project_01_infantry_aim { struct Application : tact::Application<tact::Parameter<Host>, Probe, Home, Camera, Split, Preview, Recorder, Detector, Uart, Replay, Watchdog> { Application() : Application(std::string{\"exposure: 3\\n\"}) { } explicit Application(std::string yaml) : tact::Application<tact::Parameter<Host>, Probe, Home, Camera, Split, Preview, Recorder, Detector, Uart, Replay, Watchdog>( tact::componentArgs<tact::Parameter<Host>>(std::move(yaml))) { } }; } // namespace project_01_infantry_aim #endif 禁用脚本时请从下方文本框手动复制。 modules/station.hpp 复制源码 #ifndef TACT_PROJECTS_01_INFANTRY_AIM_MODULES_STATION_HPP #define TACT_PROJECTS_01_INFANTRY_AIM_MODULES_STATION_HPP #include <cstdint> #include <iostream> #include <optional> #include <utility> #include \"../methods/armor.hpp\" #include \"../methods/command.hpp\" #include \"../types.hpp\" namespace project_01_infantry_aim { struct Diagnostic { int boots = 0; }; struct Probe : tact::Plugin<Host, tact::layer::Initial, Diagnostic> { using Plugin::Plugin; void init() override { ++boots; } }; struct Home : tact::Initial<Host> { using Initial::Initial; void init() override { init_memory<int, \"GimbalYaw\">(8); } }; struct Camera : tact::Device<Host, tact::OutPort<Frame, \"RawFrame\">> { using Device::Device; tact::GlobalWrite<int, \"GimbalYaw\"> yaw; int published = 0; int exposure = 3; void init() override { InitBus(yaw); } void replay(Frame frame, std::optional<int> angle) { if (angle) yaw.put(tact::Timestamp{frame.id}, *angle); ++published; send<\"RawFrame\">(std::move(frame)); } }; using Split = tact::DataFanout<Host, Frame, \"RawFrame\", \"FrameRouteMask\", \"PreviewFrame\", \"RecordFrame\", \"DetectFrame\">; struct Preview : tact::Module<Host, tact::Listen<\"PreviewFrame\">, tact::InPort<Frame, \"PreviewFrame\">> { using Module::Module; int count = 0; void run() override { if (get<\"PreviewFrame\">()) ++count; } }; struct Recorder : tact::Module<Host, tact::Listen<\"RecordFrame\">, tact::InPort<Frame, \"RecordFrame\">> { using Module::Module; int count = 0; void run() override { if (get<\"RecordFrame\">()) ++count; } }; struct Detector; struct Solver : tact::Process<Detector> { using Process::Process; tact::GlobalRead<int, \"GimbalYaw\"> yaw; void init() override { InitBus(yaw); } std::optional<int> solve(const Frame & frame) { auto sample = yaw.at(tact::Timestamp{frame.id}); if (!sample || !armor_valid(frame.visible, true)) { if (!sample) return std::nullopt; } if (!frame.visible || !sample) return std::nullopt; return armor_offset(frame.pixel, *sample->get()); } }; struct Aimer : tact::Process<Detector> { using Process::Process; Command make(int id, std::optional<int> offset) const { const bool ok = offset.has_value(); return {id, command_correction(offset.value_or(0), ok), ok}; } }; struct Detector : tact::Module<Host, tact::Listen<\"DetectFrame\">, tact::InPort<Frame, \"DetectFrame\">, tact::OutPort<Command, \"AimCommand\">> { using Module::Module; Solver solver{*this}; Aimer aimer{*this}; tact::LocalRW<int, \"ProcessedFrame\"> last; int produced = 0; int duplicates = 0; void init() override { InitBus(last); } void run() override { const Frame * frame = get<\"DetectFrame\">(); if (!frame) return; if (frame->id <= last.get_or(-1)) { ++duplicates; std::cout << \"dedup id=\" << frame->id << std::endl; this->parent().request_stop(); return; } last.put(frame->id); ++produced; send<\"AimCommand\">(aimer.make(frame->id, solver.solve(*frame))); } }; struct Uart : tact::Module<Host, tact::Listen<\"AimCommand\">, tact::InPort<Command, \"AimCommand\">> { using Module::Module; int accepted = 0; int rejected = 0; int correction = 0; void run() override { const Command * cmd = get<\"AimCommand\">(); if (!cmd) return; if (cmd->valid) { correction = cmd->correction; ++accepted; } else { ++rejected; } std::cout << \"id=\" << cmd->id << \" correction=\" << cmd->correction << \" valid=\" << cmd->valid << std::endl; } }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera, Split, tact::Parameter<Host>>, tact::OutPort<tact::FanoutControl, \"FrameRouteMask\">> { using Module::Module; tact::ParamReader params; Event events[4] = { {{42, 327, true}, 3, true}, {{43, 327, true}, 0, false}, {{44, 327, false}, 5, true}, {{44, 327, false}, 0, false}, }; int tick = 0; int count = 4; int exposure = 0; bool cut = false; bool record = true; void init() override { initParam(params); } void run() override { exposure = params.get<int>(\"exposure\"); getComponent<Camera>().exposure = exposure; if (cut || tick >= count) { this->parent().request_stop(); return; } auto & camera = getComponent<Camera>(); const Event & event = events[tick++]; camera.replay(event.frame, event.has_yaw ? std::optional<int>{event.yaw} : std::nullopt); send<\"FrameRouteMask\">(tact::FanoutControl{record ? 7u : 5u}); getComponent<Split>().run(); } }; struct Watchdog : tact::Module<Host, tact::Timer<50>> { using Module::Module; int ticks = 0; int limit = 80; void run() override { if (++ticks >= limit) this->parent().request_stop(); } }; } // namespace project_01_infantry_aim #endif 禁用脚本时请从下方文本框手动复制。 methods/armor.hpp 复制源码 #ifndef TACT_PROJECTS_01_INFANTRY_AIM_METHODS_ARMOR_HPP #define TACT_PROJECTS_01_INFANTRY_AIM_METHODS_ARMOR_HPP /// 像素偏差转成云台修正量。不含 TacT 类型。 inline int armor_offset(int pixel, int yaw) { return pixel - 320 + yaw; } inline bool armor_valid(bool visible, bool has_pose) { return visible && has_pose; } #endif 禁用脚本时请从下方文本框手动复制。 methods/command.hpp 复制源码 #ifndef TACT_PROJECTS_01_INFANTRY_AIM_METHODS_COMMAND_HPP #define TACT_PROJECTS_01_INFANTRY_AIM_METHODS_COMMAND_HPP inline int command_correction(int offset, bool valid) { return valid ? offset : 0; } #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/projects/02-energy.html",
    "系统示例：能量机关",
    "旋转激活机关：小符与大符切换，预测窗口，两个脉冲合成一次击打。 这是系统示例，不是主课续篇。 对照实验 C / 实验 E。场景： --large 切到大符。 目标 project_02_energy_rune 场景 --large cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target project_02_energy_rune ./build-learn/examples/project_02_energy_rune --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { project_02_energy_rune::Application app; auto & driver = app.getComponent<project_02_energy_rune::Driver>(); auto & striker = app.getComponent<project_02_energy_rune::Striker>(); auto & activator = app.getComponent<project_02_energy_rune::Activator>(); auto & watchdog = app.getComponent<project_02_energy_rune::Watchdog>(); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") { driver.limit = 4; striker.limit = 2; watchdog.limit = 40; } if (arg == \"--large\") driver.large = true; } app.init(); app.spin(); std::cout << \"mode=\" << (driver.large ? \"large\" : \"small\") << \" hits=\" << striker.hits << \" activations=\" << activator.activations << \" window=\" << striker.last_window << std::endl; return striker.hits >= 1 && activator.activations == striker.hits ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_PROJECTS_02_ENERGY_RUNE_APPLICATION_HPP #define TACT_PROJECTS_02_ENERGY_RUNE_APPLICATION_HPP #include \"modules/station.hpp\" namespace project_02_energy_rune { using Application = tact::Application<SmallSource, LargeSource, Select, Predictor, Striker, Activator, Driver, Watchdog>; } // namespace project_02_energy_rune #endif 禁用脚本时请从下方文本框手动复制。 modules/station.hpp 复制源码 #ifndef TACT_PROJECTS_02_ENERGY_RUNE_MODULES_STATION_HPP #define TACT_PROJECTS_02_ENERGY_RUNE_MODULES_STATION_HPP #include <cstddef> #include <iostream> #include <utility> #include \"../methods/predict.hpp\" #include \"../methods/pulse.hpp\" #include \"../types.hpp\" namespace project_02_energy_rune { struct SmallSource : tact::Device<Host, tact::OutPort<Face, \"SmallFace\">> { using Device::Device; int published = 0; void replay(Face face) { ++published; send<\"SmallFace\">(std::move(face)); } }; struct LargeSource : tact::Device<Host, tact::OutPort<Face, \"LargeFace\">> { using Device::Device; int published = 0; void replay(Face face) { ++published; send<\"LargeFace\">(std::move(face)); } }; using Select = tact::DataSelector<Host, Face, \"SelectedFace\", \"RuneSelection\", \"SmallFace\", \"LargeFace\">; struct Predictor; struct Window : tact::Process<Predictor> { using Process::Process; int compute(const Face & face, bool large) const { return predict_window(face.speed, large); } }; struct Predictor : tact::Module<Host, tact::Signal, tact::InPort<Face, \"SelectedFace\">, tact::OutPort<Hit, \"HitWindow\">> { using Module::Module; Window window{*this}; tact::LocalRW<int, \"RuneMode\"> mode; int predicted = 0; void init() override { InitBus(mode); } void run() override { const Face * face = get<\"SelectedFace\">(); if (!face) return; const bool large = mode.get_or(0) != 0; ++predicted; send<\"HitWindow\">(Hit{face->id, window.compute(*face, large)}); } }; struct PairTrigger : tact::Signal { int pulses = 0; void pulse() { if (++pulses % 2 == 0) notify(); } }; struct Striker : tact::Module<Host, PairTrigger, tact::InPort<Hit, \"HitWindow\">, tact::OutPort<Hit, \"ActivatePulse\">> { using Module::Module; int hits = 0; int last_window = 0; int limit = 6; void run() override { const Hit * hit = get<\"HitWindow\">(); if (!hit || !activation_ready(hit->window, hits)) return; last_window = hit->window; ++hits; send<\"ActivatePulse\">(Hit{hit->id, hit->window}); std::cout << \"hit id=\" << hit->id << \" window=\" << hit->window << \" hits=\" << hits << std::endl; if (hits >= limit) this->parent().request_stop(); } }; struct Activator : tact::Module<Host, tact::Listen<\"ActivatePulse\">, tact::InPort<Hit, \"ActivatePulse\">> { using Module::Module; int activations = 0; int last = 0; void run() override { const Hit * hit = get<\"ActivatePulse\">(); if (!hit) return; last = hit->window; ++activations; } }; struct Driver : tact::Module<Host, tact::Timer<120>, tact::Depends<SmallSource, LargeSource, Select, Predictor, Striker>, tact::OutPort<tact::SelectorControl, \"RuneSelection\">> { using Module::Module; tact::LocalRW<int, \"RuneMode\"> mode; int tick = 0; int limit = 8; bool large = false; void init() override { InitBus(mode); } void run() override { if (tick >= limit) { this->parent().request_stop(); return; } mode.put(large ? 1 : 0); getComponent<SmallSource>().replay({10 + tick, 6}); getComponent<LargeSource>().replay({20 + tick, 16}); send<\"RuneSelection\">(tact::SelectorControl{large ? std::size_t{1} : std::size_t{0}}); getComponent<Select>().run(); getComponent<Predictor>().run(); getComponent<Striker>().pulse(); getComponent<Striker>().pulse(); ++tick; } }; struct Watchdog : tact::Module<Host, tact::Timer<50>> { using Module::Module; int ticks = 0; int limit = 80; void run() override { if (++ticks >= limit) this->parent().request_stop(); } }; } // namespace project_02_energy_rune #endif 禁用脚本时请从下方文本框手动复制。 methods/predict.hpp 复制源码 #ifndef TACT_PROJECTS_02_ENERGY_RUNE_METHODS_PREDICT_HPP #define TACT_PROJECTS_02_ENERGY_RUNE_METHODS_PREDICT_HPP inline int predict_window(int speed, bool large) { return large ? speed / 2 + 4 : speed + 2; } #endif 禁用脚本时请从下方文本框手动复制。 methods/pulse.hpp 复制源码 #ifndef TACT_PROJECTS_02_ENERGY_RUNE_METHODS_PULSE_HPP #define TACT_PROJECTS_02_ENERGY_RUNE_METHODS_PULSE_HPP inline bool activation_ready(int window, int tick) { return tick >= 0 && window > 0; } #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/projects/03-radar.html",
    "系统示例：雷达站",
    "全场多目标感知：左右相机乱序或缺帧不误配，两套雷达实例互不串状态。 这是系统示例，不是主课续篇。 对照实验 G / L05。场景： --swap 、 --drop 、 --isolate 。 目标 project_03_radar_station 场景 --swap 、 --drop 、 --isolate cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target project_03_radar_station ./build-learn/examples/project_03_radar_station --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> #include <thread> int main(int argc, char ** argv) { bool fast = false; bool swap = false; bool drop = false; bool isolate = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--swap\") swap = true; if (arg == \"--drop\") drop = true; if (arg == \"--isolate\") isolate = true; } const auto configure = [&](project_03_radar_station::Application & app, int seed) { auto & replay = app.getComponent<project_03_radar_station::Replay>(); auto & watchdog = app.getComponent<project_03_radar_station::Watchdog>(); replay.swap = swap; replay.drop = drop; replay.limit = fast ? 2 : 6; watchdog.limit = fast ? 40 : 80; replay.seed = seed; }; if (isolate) { project_03_radar_station::Application first; project_03_radar_station::Application second; configure(first, 0); configure(second, 10); first.getComponent<project_03_radar_station::Replay>().swap = false; first.getComponent<project_03_radar_station::Replay>().drop = false; second.getComponent<project_03_radar_station::Replay>().swap = false; second.getComponent<project_03_radar_station::Replay>().drop = false; first.init(); second.init(); std::jthread worker([&] { first.spin(); }); second.spin(); worker.join(); const int a = first.getComponent<project_03_radar_station::Fusion>().paired; const int b = second.getComponent<project_03_radar_station::Fusion>().paired; std::cout << \"first=\" << a << \" second=\" << b << std::endl; return a > 0 && b > 0 ? 0 : 1; } project_03_radar_station::Application app; configure(app, 0); app.init(); app.spin(); auto & fusion = app.getComponent<project_03_radar_station::Fusion>(); auto & tracker = app.getComponent<project_03_radar_station::Tracker>(); std::cout << \"paired=\" << fusion.paired << \" mismatches=\" << fusion.mismatches << \" reports=\" << tracker.reports << std::endl; if (swap || drop) return fusion.mismatches >= 1 ? 0 : 1; return fusion.paired >= 1 && tracker.reports == fusion.paired ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_PROJECTS_03_RADAR_STATION_APPLICATION_HPP #define TACT_PROJECTS_03_RADAR_STATION_APPLICATION_HPP #include \"modules/station.hpp\" namespace project_03_radar_station { using Application = tact::Application<LeftCamera, RightCamera, Fusion, Tracker, Reporter, Replay, Watchdog>; } // namespace project_03_radar_station #endif 禁用脚本时请从下方文本框手动复制。 modules/station.hpp 复制源码 #ifndef TACT_PROJECTS_03_RADAR_STATION_MODULES_STATION_HPP #define TACT_PROJECTS_03_RADAR_STATION_MODULES_STATION_HPP #include <iostream> #include <utility> #include \"../methods/pair.hpp\" #include \"../methods/track.hpp\" #include \"../types.hpp\" namespace project_03_radar_station { struct LeftCamera : tact::Device<Host, tact::OutPort<Sample, \"LeftSample\">> { using Device::Device; int published = 0; void replay(Sample sample) { ++published; send<\"LeftSample\">(std::move(sample)); } }; struct RightCamera : tact::Device<Host, tact::OutPort<Sample, \"RightSample\">> { using Device::Device; int published = 0; void replay(Sample sample) { ++published; send<\"RightSample\">(std::move(sample)); } }; struct Fusion : tact::Module<Host, tact::Signal, tact::InPort<Sample, \"LeftSample\">, tact::InPort<Sample, \"RightSample\">, tact::OutPort<Pair, \"FusedTrack\">> { using Module::Module; int paired = 0; int mismatches = 0; int last_x = 0; void run() override { const Sample * left = get<\"LeftSample\">(); const Sample * right = get<\"RightSample\">(); if (!left || !right || !stamps_match(left->stamp, right->stamp)) { ++mismatches; std::cout << \"mismatch left=\" << (left ? left->stamp : -1) << \" right=\" << (right ? right->stamp : -1) << std::endl; return; } last_x = fuse_x(left->x, right->x); ++paired; send<\"FusedTrack\">(Pair{left->id, left->stamp, last_x}); } }; struct Tracker; struct Count : tact::Process<Tracker> { using Process::Process; tact::LocalRW<int, \"TrackHits\"> hits; void init() override { InitBus(hits); } void run() override { hits.put(next_hits(hits.get_or(0))); } }; struct Tracker : tact::Module<Host, tact::Listen<\"FusedTrack\">, tact::InPort<Pair, \"FusedTrack\">, tact::OutPort<Pair, \"TrackReport\">> { using Module::Module; Count count{*this}; tact::LocalRW<int, \"TrackHits\"> hits; tact::LocalRW<int, \"LastX\"> last; int reports = 0; void init() override { InitBus(hits); InitBus(last); } void run() override { const Pair * pair = get<\"FusedTrack\">(); if (!pair) return; count.run(); last.put(pair->x); ++reports; send<\"TrackReport\">(Pair{pair->id, pair->stamp, pair->x}); } }; struct Reporter : tact::Module<Host, tact::Listen<\"TrackReport\">, tact::InPort<Pair, \"TrackReport\">> { using Module::Module; int received = 0; int last_x = 0; void run() override { const Pair * pair = get<\"TrackReport\">(); if (!pair) return; last_x = pair->x; ++received; std::cout << \"paired=\" << received << \" x=\" << last_x << std::endl; } }; struct Replay : tact::Module<Host, tact::Timer<120>, tact::Depends<LeftCamera, RightCamera, Fusion>> { using Module::Module; int tick = 0; int seed = 0; int limit = 6; bool swap = false; bool drop = false; void run() override { if (tick >= limit) { this->parent().request_stop(); return; } const int stamp = 100 + tick; getComponent<LeftCamera>().replay({tick, stamp, 10 + tick + seed}); if (!(drop && tick == 1)) { const int right_stamp = swap ? stamp + 1 : stamp; getComponent<RightCamera>().replay({tick, right_stamp, 12 + tick + seed}); } getComponent<Fusion>().run(); ++tick; } }; struct Watchdog : tact::Module<Host, tact::Timer<50>> { using Module::Module; int ticks = 0; int limit = 80; void run() override { if (++ticks >= limit) this->parent().request_stop(); } }; } // namespace project_03_radar_station #endif 禁用脚本时请从下方文本框手动复制。 methods/pair.hpp 复制源码 #ifndef TACT_PROJECTS_03_RADAR_STATION_METHODS_PAIR_HPP #define TACT_PROJECTS_03_RADAR_STATION_METHODS_PAIR_HPP inline bool stamps_match(int left, int right) { return left == right; } inline int fuse_x(int left, int right) { return (left + right) / 2; } #endif 禁用脚本时请从下方文本框手动复制。 methods/track.hpp 复制源码 #ifndef TACT_PROJECTS_03_RADAR_STATION_METHODS_TRACK_HPP #define TACT_PROJECTS_03_RADAR_STATION_METHODS_TRACK_HPP inline int next_hits(int hits) { return hits + 1; } #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/projects/04-gimbal.html",
    "系统示例：云台底盘",
    "运动控制：IMU 姿态、云台设定和底盘速度必须确认；慢环触发预算告警。 这是系统示例，不是主课续篇。 对照实验 D / L11。场景： --slow 。 目标 project_04_gimbal_chassis 场景 --slow cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target project_04_gimbal_chassis ./build-learn/examples/project_04_gimbal_chassis --fast main.cpp 复制源码 #include \"application.hpp\" #include <chrono> #include <string_view> int main(int argc, char ** argv) { project_04_gimbal_chassis::Application app; auto & operator_ = app.getComponent<project_04_gimbal_chassis::Operator>(); auto & motor = app.getComponent<project_04_gimbal_chassis::GimbalFollow>(); auto & watchdog = app.getComponent<project_04_gimbal_chassis::Watchdog>(); auto & replay = app.getComponent<project_04_gimbal_chassis::Replay>(); bool slow = false; for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") { operator_.limit = 2; replay.limit = 4; watchdog.limit = 40; } if (arg == \"--slow\") slow = true; } motor.slow = slow; app.diagnostics.run_budget = std::chrono::milliseconds(40); app.diagnostics.delivery_budget = std::chrono::milliseconds(40); app.init(); app.spin(); std::cout << \"gimbal=\" << operator_.gimbal << \" chassis=\" << operator_.chassis << \" confirmed=\" << operator_.confirmed << \" imu=\" << replay.tick << std::endl; return operator_.confirmed >= 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_APPLICATION_HPP #define TACT_PROJECTS_04_GIMBAL_CHASSIS_APPLICATION_HPP #include \"modules/station.hpp\" namespace project_04_gimbal_chassis { using Application = tact::Application<Home, Imu, GimbalServer, ChassisServer, Operator, GimbalFollow, ChassisDrive, Replay, Watchdog>; } // namespace project_04_gimbal_chassis #endif 禁用脚本时请从下方文本框手动复制。 modules/station.hpp 复制源码 #ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_MODULES_STATION_HPP #define TACT_PROJECTS_04_GIMBAL_CHASSIS_MODULES_STATION_HPP #include <chrono> #include <iostream> #include <thread> #include <utility> #include \"../methods/attitude.hpp\" #include \"../methods/setpoint.hpp\" #include \"../types.hpp\" namespace project_04_gimbal_chassis { struct Home : tact::Initial<Host> { using Initial::Initial; void init() override { init_memory<int, \"GimbalYaw\">(0); } }; struct Imu : tact::Device<Host, tact::OutPort<ImuSample, \"ImuSample\">> { using Device::Device; tact::GlobalWrite<int, \"GimbalYaw\"> yaw; int published = 0; void init() override { InitBus(yaw); } void replay(ImuSample sample) { yaw.put(tact::Timestamp{sample.t}, wrap_yaw(sample.yaw)); ++published; send<\"ImuSample\">(std::move(sample)); } }; struct GimbalServer : tact::Server<Host, int, \"GimbalRequest\", int, \"GimbalReply\"> { using Server::Server; int serve(const int & yaw) override { return wrap_yaw(yaw); } }; struct ChassisServer : tact::Server<Host, int, \"ChassisRequest\", int, \"ChassisReply\"> { using Server::Server; int serve(const int & vx) override { return clamp_speed(vx); } }; struct Operator; struct Planner : tact::Process<Operator> { using Process::Process; tact::GlobalRead<int, \"GimbalYaw\"> yaw; void init() override { InitBus(yaw); } int target(int desired) const { const int * measured = yaw.latest(); return follow_yaw(measured ? *measured : 0, desired); } }; struct Operator : tact::Module<Host, tact::Timer<80>, tact::ResponsePort<int, \"GimbalRequest\">, tact::RequestPort<int, \"GimbalReply\">, tact::ResponsePort<int, \"ChassisRequest\">, tact::RequestPort<int, \"ChassisReply\">, tact::OutPort<int, \"DriveCommand\">> { using Module::Module; Planner planner{*this}; int limit = 8; int confirmed = 0; int gimbal = 0; int chassis = 0; bool sent = false; void run() override { if (!sent) { deliver<\"GimbalRequest\">(planner.target(30 + confirmed)); deliver<\"ChassisRequest\">(20 + confirmed); sent = true; return; } const auto * gyaw = take<\"GimbalReply\">(); const auto * vx = take<\"ChassisReply\">(); if (!gyaw || !vx) return; gimbal = *gyaw; chassis = *vx; send<\"DriveCommand\">(int{*vx}); sent = false; ++confirmed; std::cout << \"gimbal=\" << gimbal << \" chassis=\" << chassis << \" confirmed=\" << confirmed << std::endl; if (confirmed >= limit) this->parent().request_stop(); } }; struct GimbalFollow : tact::Module<Host, tact::Listen<\"ImuSample\">, tact::InPort<ImuSample, \"ImuSample\">> { using Module::Module; tact::GlobalRead<int, \"GimbalYaw\"> yaw; int last = 0; int seen = 0; bool slow = false; void init() override { InitBus(yaw); } void run() override { if (slow && seen == 0) std::this_thread::sleep_for(std::chrono::milliseconds(80)); const ImuSample * sample = get<\"ImuSample\">(); if (!sample) return; if (const int * value = yaw.latest()) last = *value; ++seen; } }; struct ChassisDrive : tact::Module<Host, tact::Listen<\"DriveCommand\">, tact::InPort<int, \"DriveCommand\">> { using Module::Module; int last = 0; void run() override { if (const int * speed = get<\"DriveCommand\">()) last = *speed; } }; struct Replay : tact::Module<Host, tact::Timer<80>, tact::Depends<Imu>> { using Module::Module; int tick = 0; int limit = 12; void run() override { if (tick >= limit) return; getComponent<Imu>().replay({tick, 4 * tick}); ++tick; } }; struct Watchdog : tact::Module<Host, tact::Timer<50>> { using Module::Module; int ticks = 0; int limit = 80; void run() override { if (++ticks >= limit) this->parent().request_stop(); } }; } // namespace project_04_gimbal_chassis #endif 禁用脚本时请从下方文本框手动复制。 methods/attitude.hpp 复制源码 #ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_METHODS_ATTITUDE_HPP #define TACT_PROJECTS_04_GIMBAL_CHASSIS_METHODS_ATTITUDE_HPP inline int wrap_yaw(int yaw) { return yaw % 360; } #endif 禁用脚本时请从下方文本框手动复制。 methods/setpoint.hpp 复制源码 #ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_METHODS_SETPOINT_HPP #define TACT_PROJECTS_04_GIMBAL_CHASSIS_METHODS_SETPOINT_HPP inline int clamp_speed(int vx) { return vx > 40 ? 40 : vx; } inline int follow_yaw(int measured, int target) { return target - measured; } #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/projects/05-referee.html",
    "系统示例：裁判地面站",
    "比赛编排与运维：裁判事件分流到 HUD 与日志，在线改参，双操作席隔离。 这是系统示例，不是主课续篇。 对照实验 A / 实验 B / 实验 F。场景： --isolate 。需要 YAML。 目标 project_05_referee_station 场景 --isolate 、 TACT_WITH_YAML cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target project_05_referee_station ./build-learn/examples/project_05_referee_station --fast main.cpp 复制源码 #include \"application.hpp\" #include <string> #include <string_view> #include <thread> int main(int argc, char ** argv) { bool fast = false; bool isolate = false; bool live = true; const std::string path = tact::config_path(argc, argv, \"hp_warn: 50\\n\"); for (int i = 1; i < argc; ++i) { const std::string_view arg(argv[i]); if (arg == \"--fast\") fast = true; if (arg == \"--isolate\") isolate = true; if (arg == \"--no-live\") live = false; } if (path.empty()) return 0; const std::string yaml = path; const auto configure = [&](project_05_referee_station::Application & app) { auto & tuner = app.getComponent<project_05_referee_station::Tuner>(); auto & watchdog = app.getComponent<project_05_referee_station::Watchdog>(); tuner.live = live; tuner.limit = fast ? 3 : 6; watchdog.limit = fast ? 40 : 80; }; if (isolate) { project_05_referee_station::Application first(yaml); project_05_referee_station::Application second(\"hp_warn: 20\\n\"); configure(first); configure(second); first.getComponent<project_05_referee_station::Tuner>().live = false; second.getComponent<project_05_referee_station::Tuner>().live = false; first.init(); second.init(); std::jthread worker([&] { first.spin(); }); second.spin(); worker.join(); const int a = first.getComponent<project_05_referee_station::Tuner>().before; const int b = second.getComponent<project_05_referee_station::Tuner>().before; std::cout << \"first=\" << a << \" second=\" << b << std::endl; return a != b && a > 0 && b > 0 ? 0 : 1; } project_05_referee_station::Application app(yaml); configure(app); auto & hud = app.getComponent<project_05_referee_station::Hud>(); auto & log = app.getComponent<project_05_referee_station::Log>(); auto & probe = app.getComponent<project_05_referee_station::Probe>(); auto & tuner = app.getComponent<project_05_referee_station::Tuner>(); app.init(); app.spin(); std::cout << \"phase=\" << hud.last_phase << \" hud_n=\" << hud.count << \" log_n=\" << log.count << \" boots=\" << probe.boots << \" warn=\" << tuner.after << std::endl; return hud.last_phase == 9 && hud.count >= 1 && probe.boots == 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_PROJECTS_05_REFEREE_STATION_APPLICATION_HPP #define TACT_PROJECTS_05_REFEREE_STATION_APPLICATION_HPP #include \"modules/station.hpp\" namespace project_05_referee_station { struct Application : tact::Application<tact::Parameter<Host>, Probe, Referee, Split, Hud, Log, Status, Tuner, Replay, Watchdog> { Application() : Application(std::string{\"hp_warn: 50\\n\"}) {} explicit Application(std::string yaml) : tact::Application<tact::Parameter<Host>, Probe, Referee, Split, Hud, Log, Status, Tuner, Replay, Watchdog>( tact::componentArgs<tact::Parameter<Host>>(std::move(yaml))) { } }; } // namespace project_05_referee_station #endif 禁用脚本时请从下方文本框手动复制。 modules/station.hpp 复制源码 #ifndef TACT_PROJECTS_05_REFEREE_STATION_MODULES_STATION_HPP #define TACT_PROJECTS_05_REFEREE_STATION_MODULES_STATION_HPP #include <cstdint> #include <iostream> #include <utility> #include \"../methods/fsm.hpp\" #include \"../methods/hud.hpp\" #include \"../types.hpp\" namespace project_05_referee_station { struct Diagnostic { int boots = 0; }; struct Probe : tact::Plugin<Host, tact::layer::Initial, Diagnostic> { using Plugin::Plugin; void init() override { ++boots; } }; struct Referee : tact::Device<Host, tact::OutPort<Event, \"RawEvent\">> { using Device::Device; int published = 0; void replay(Event event) { ++published; send<\"RawEvent\">(std::move(event)); } }; using Split = tact::DataFanout<Host, Event, \"RawEvent\", \"EventRouteMask\", \"HudEvent\", \"LogEvent\">; struct Hud; struct Advance : tact::Process<Hud> { using Process::Process; int apply(int phase, int hp) const { return next_phase(phase, hp); } }; struct Hud : tact::Module<Host, tact::Listen<\"HudEvent\">, tact::InPort<Event, \"HudEvent\">, tact::OutPort<int, \"MatchPhase\">> { using Module::Module; Advance advance{*this}; tact::LocalRW<int, \"PhaseState\"> phase; int count = 0; int last = 0; int last_phase = 0; int warnings = 0; int warn_hp = 50; void init() override { InitBus(phase); } void run() override { const Event * event = get<\"HudEvent\">(); if (!event) return; last = hud_code(event->phase, event->hp); last_phase = advance.apply(event->phase, event->hp); phase.put(last_phase); if (low_hp(event->hp, warn_hp)) ++warnings; ++count; send<\"MatchPhase\">(int{last_phase}); std::cout << \"phase=\" << last_phase << \" hp=\" << event->hp << \" warn=\" << warnings << std::endl; } }; struct Log : tact::Module<Host, tact::Listen<\"LogEvent\">, tact::InPort<Event, \"LogEvent\">> { using Module::Module; int count = 0; int last_hp = 0; void run() override { const Event * event = get<\"LogEvent\">(); if (!event) return; last_hp = event->hp; ++count; } }; struct Status : tact::Module<Host, tact::Listen<\"MatchPhase\">, tact::InPort<int, \"MatchPhase\">> { using Module::Module; int last = 0; void run() override { if (const int * phase = get<\"MatchPhase\">()) last = *phase; } }; struct Tuner : tact::Module<Host, tact::Timer<100>, tact::Depends<tact::Parameter<Host>, Hud>> { using Module::Module; tact::ParamReader params; int sample = 0; int limit = 6; int before = 0; int after = 0; bool live = true; void init() override { initParam(params); } void run() override { auto & hud = getComponent<Hud>(); hud.warn_hp = params.get<int>(\"hp_warn\"); if (sample == 0) before = hud.warn_hp; if (live && sample == 2) getComponent<tact::Parameter<Host>>().set(\"hp_warn\", 80); after = params.get<int>(\"hp_warn\"); hud.warn_hp = after; ++sample; } }; struct Replay : tact::Module<Host, tact::Timer<120>, tact::Depends<Referee, Split>, tact::OutPort<tact::FanoutControl, \"EventRouteMask\">> { using Module::Module; Event events[4] = {{1, 100}, {2, 60}, {3, 40}, {4, 0}}; int tick = 0; int count = 4; bool log = true; void run() override { if (tick >= count) { this->parent().request_stop(); return; } getComponent<Referee>().replay(events[tick++]); send<\"EventRouteMask\">(tact::FanoutControl{log ? 3u : 1u}); getComponent<Split>().run(); } }; struct Watchdog : tact::Module<Host, tact::Timer<50>> { using Module::Module; int ticks = 0; int limit = 80; void run() override { if (++ticks >= limit) this->parent().request_stop(); } }; } // namespace project_05_referee_station #endif 禁用脚本时请从下方文本框手动复制。 methods/fsm.hpp 复制源码 #ifndef TACT_PROJECTS_05_REFEREE_STATION_METHODS_FSM_HPP #define TACT_PROJECTS_05_REFEREE_STATION_METHODS_FSM_HPP inline int next_phase(int phase, int hp) { return hp <= 0 ? 9 : phase; } inline bool low_hp(int hp, int warn) { return hp <= warn; } #endif 禁用脚本时请从下方文本框手动复制。 methods/hud.hpp 复制源码 #ifndef TACT_PROJECTS_05_REFEREE_STATION_METHODS_HUD_HPP #define TACT_PROJECTS_05_REFEREE_STATION_METHODS_HUD_HPP inline int hud_code(int phase, int hp) { return phase * 1000 + hp; } #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/snapshots/s1-two-modules.html",
    "快照 1：可退出的双模块程序",
    "交付一个能持续运行、能主动退出的双模块程序。 本快照可从干净构建目录启动，不必先完成上一章或复制源文件。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_s1_two_modules ./build-learn/examples/learn_s1_two_modules --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_s1_two_modules::Application app; auto & receiver = app.getComponent<learn_s1_two_modules::Receiver>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") receiver.limit = 2; app.init(); app.spin(); return receiver.result == 6 + receiver.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_S1_TWO_MODULES_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_S1_TWO_MODULES_APPLICATION_HPP #include <iostream> #include \"tact/tact.hpp\" namespace learn_s1_two_modules { using Host = tact::Application<>; struct Source : tact::Module<Host, tact::Timer<200>, tact::OutPort<int, \"RawSample\">> { using Module::Module; int sample = 7; void run() override { send<\"RawSample\">(sample++); } }; struct Receiver : tact::Module<Host, tact::Listen<\"RawSample\">, tact::InPort<int, \"RawSample\">> { using Module::Module; int result = -1; int limit = 10; void run() override { const auto * input = get<\"RawSample\">(); if (!input) return; result = *input; std::cout << \"sample=\" << result << std::endl; if (result >= 6 + limit) this->parent().request_stop(); } }; using Application = tact::Application<Receiver, Source>; } // namespace learn_s1_two_modules #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/snapshots/s2-capture.html",
    "快照 2：可替换采集源",
    "交付可替换采集源的回放程序。 本快照可从干净构建目录启动，不必先完成上一章或复制源文件。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_s2_capture ./build-learn/examples/learn_s2_capture --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_s2_capture::Application app; auto & replay = app.getComponent<learn_s2_capture::Replay>(); auto & detector = app.getComponent<learn_s2_capture::Detector>(); if (argc == 2 && std::string_view(argv[1]) == \"--fast\") { replay.limit = 2; detector.limit = 2; } app.init(); app.spin(); return detector.last == 41 + replay.limit && detector.received == replay.limit ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_S2_CAPTURE_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_S2_CAPTURE_APPLICATION_HPP #include <iostream> #include \"tact/tact.hpp\" namespace learn_s2_capture { using Host = tact::Application<>; struct Camera : tact::Device<Host, tact::OutPort<int, \"RawFrame\">> { using Device::Device; void replay(int frame) { send<\"RawFrame\">(int{frame}); } }; struct Detector : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<int, \"RawFrame\">> { using Module::Module; int last = -1; int received = 0; int limit = 10; void run() override { const int * frame = get<\"RawFrame\">(); if (!frame) return; last = *frame; ++received; std::cout << \"frame=\" << last << std::endl; if (received >= limit) this->parent().request_stop(); } }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>> { using Module::Module; int next = 42; int limit = 10; void run() override { if (next >= 42 + limit) return; getComponent<Camera>().replay(next++); } }; using Application = tact::Application<Camera, Detector, Replay>; } // namespace learn_s2_capture #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/snapshots/s3-validity.html",
    "快照 3：带时间与有效性的数据链",
    "输出包含帧号、有效性和去重证据。 本快照可从干净构建目录启动，不必先完成上一章或复制源文件。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_s3_validity ./build-learn/examples/learn_s3_validity --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { (void)argc; (void)argv; learn_s3_validity::Application app; auto & fusion = app.getComponent<learn_s3_validity::Fusion>(); app.init(); app.spin(); return fusion.valid == 1 && fusion.invalid == 2 && fusion.duplicates >= 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_S3_VALIDITY_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_S3_VALIDITY_APPLICATION_HPP #include <iostream> #include <optional> #include \"tact/tact.hpp\" namespace learn_s3_validity { using Host = tact::Application<>; struct Frame { int id; bool visible; }; struct Camera : tact::Device<Host, tact::OutPort<Frame, \"RawFrame\">> { using Device::Device; tact::GlobalWrite<int, \"GimbalYaw\"> yaw; void init() override { InitBus(yaw); } void replay(Frame frame, std::optional<int> pose) { if (pose) yaw.put(tact::Timestamp{frame.id}, *pose); send<\"RawFrame\">(frame); } }; struct Fusion : tact::Module<Host, tact::Listen<\"RawFrame\">, tact::InPort<Frame, \"RawFrame\">, tact::OutPort<int, \"Result\">> { using Module::Module; tact::GlobalRead<int, \"GimbalYaw\"> yaw; tact::LocalRW<int, \"ProcessedFrame\"> last; int valid = 0; int invalid = 0; int duplicates = 0; void init() override { InitBus(yaw); InitBus(last); } void run() override { const Frame * frame = get<\"RawFrame\">(); if (!frame) return; if (frame->id <= last.get_or(-1)) { ++duplicates; std::cout << \"dedup id=\" << frame->id << std::endl; this->parent().request_stop(); return; } last.put(frame->id); auto pose = yaw.at(tact::Timestamp{frame->id}); const bool ok = pose && frame->visible; if (ok) ++valid; else ++invalid; send<\"Result\">(ok ? *pose->get() : -1); std::cout << \"id=\" << frame->id << \" valid=\" << ok << \" valid_n=\" << valid << \" invalid_n=\" << invalid << std::endl; } }; struct Sink : tact::Module<Host, tact::Listen<\"Result\">, tact::InPort<int, \"Result\">> { using Module::Module; int received = 0; void run() override { if (get<\"Result\">()) ++received; } }; struct Replay : tact::Module<Host, tact::Timer<200>, tact::Depends<Camera>> { using Module::Module; int tick = 0; void run() override { auto & camera = getComponent<Camera>(); switch (tick++) { case 0: camera.replay({10, true}, 12); break; case 1: camera.replay({11, true}, std::nullopt); break; case 2: camera.replay({12, false}, 5); break; default: camera.replay({12, false}, std::nullopt); break; } } }; using Application = tact::Application<Camera, Fusion, Replay, Sink>; } // namespace learn_s3_validity #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "learn/snapshots/s4-replay.html",
    "快照 4：完整回放应用",
    "完整回放应用，输入契约与第 12 课相同。 本快照可从干净构建目录启动，不必先完成上一章或复制源文件。 cmake -S . -B build-learn -DTACT_BUILD_EXAMPLES=ON -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF -DTACT_VIEW_STRUCT=OFF cmake --build build-learn --target learn_s4_replay ./build-learn/examples/learn_s4_replay --fast main.cpp 复制源码 #include \"application.hpp\" #include <string_view> int main(int argc, char ** argv) { learn_12_replay::Application app; auto & uart = app.getComponent<learn_12_replay::UartSink>(); auto & detector = app.getComponent<learn_12_replay::Detector>(); (void)argc; (void)argv; app.init(); app.spin(); std::cout << \"correction=\" << uart.correction << \" valid=\" << uart.accepted << \" invalid=\" << uart.rejected << std::endl; return uart.accepted == 1 && uart.rejected == 2 && uart.correction == 10 && detector.duplicates >= 1 ? 0 : 1; } 禁用脚本时请从下方文本框手动复制。 application.hpp 复制源码 #ifndef TACT_EXAMPLES_LEARN_S4_REPLAY_APPLICATION_HPP #define TACT_EXAMPLES_LEARN_S4_REPLAY_APPLICATION_HPP #include \"../12_replay/application.hpp\" namespace learn_s4_replay { using Host = learn_12_replay::Host; using Application = learn_12_replay::Application; } // namespace learn_s4_replay #endif 禁用脚本时请从下方文本框手动复制。"
  ],
  [
    "Diagnostics.html#TACT-E1001",
    "TACT-E1001 输入缺少输出端",
    "核对大小写，确认生产者已装配且参与检查"
  ],
  [
    "Diagnostics.html#TACT-E1002",
    "TACT-E1002 输出缺少输入端",
    "补齐消费者或移除不用的输出"
  ],
  [
    "Diagnostics.html#TACT-E1003",
    "TACT-E1003 同一 Topic 有多个输出",
    "分配不同 Topic，或用 DataSelector 择一"
  ],
  [
    "Diagnostics.html#TACT-E1004",
    "TACT-E1004 同一 Topic 有多个输入",
    "显式多路输出或用 DataFanout"
  ],
  [
    "Diagnostics.html#TACT-E1005",
    "TACT-E1005 两端载荷类型不同",
    "统一类型或增加显式转换组件"
  ],
  [
    "Diagnostics.html#TACT-E1006",
    "TACT-E1006 普通端口与可靠端口混接",
    "OutPort 配 InPort，ResponsePort 配 RequestPort"
  ],
  [
    "Diagnostics.html#TACT-E1007",
    "TACT-E1007 同一组件重复声明 Topic",
    "删除重复声明或区分输入和输出名字"
  ],
  [
    "Diagnostics.html#TACT-E1008",
    "TACT-E1008 读取未声明的输入",
    "对照本组件输入列表核对 get 或 handle 的名字"
  ],
  [
    "Diagnostics.html#TACT-E1009",
    "TACT-E1009 写入未声明的输出",
    "检查 send 的 Topic 是否由本组件声明"
  ],
  [
    "Diagnostics.html#TACT-E1010",
    "TACT-E1010 发送值不能按端口契约构造载荷",
    "检查实参、所有权及 DataHandle 对应的类型"
  ],
  [
    "Diagnostics.html#TACT-E1011",
    "TACT-E1011 收发函数与端口类别不符",
    "普通端口用 send/get，可靠端口用 deliver/take"
  ],
  [
    "Diagnostics.html#TACT-E1012",
    "TACT-E1012 Topic 名称为空",
    "使用有业务含义的非空名称"
  ],
  [
    "Diagnostics.html#TACT-E2001",
    "TACT-E2001 类型不满足触发器契约",
    "从 Timer、Listen、Signal 或合规自定义触发器中选择"
  ],
  [
    "Diagnostics.html#TACT-E2002",
    "TACT-E2002 Listen 指定的名字在本组件不存在",
    "将监听名改为实际输入名"
  ],
  [
    "Diagnostics.html#TACT-E2003",
    "TACT-E2003 Listen 指向输出端",
    "改为监听上游输入"
  ],
  [
    "Diagnostics.html#TACT-E2004",
    "TACT-E2004 Timer 周期不为正",
    "使用正周期并核对时间单位"
  ],
  [
    "Diagnostics.html#TACT-E2005",
    "TACT-E2005 自定义触发器缺少必要接口",
    "按触发器类别补齐等待、通知或停止能力"
  ],
  [
    "Diagnostics.html#TACT-E2006",
    "TACT-E2006 不允许调度的组件声明了触发器",
    "将等待职责交给 Module"
  ],
  [
    "Diagnostics.html#TACT-E2007",
    "TACT-E2007 驱动端存在，但不满足所选触发器的输入契约",
    "核对驱动端类别和等待机制"
  ],
  [
    "Diagnostics.html#TACT-E2008",
    "TACT-E2008 等待或停机接口存在但不可按约定调用",
    "检查访问权限、参数、返回类型及重载隐藏"
  ],
  [
    "Diagnostics.html#TACT-E3001",
    "TACT-E3001 Process 的直接父组件不是 Module",
    "将同步过程挂到调用它的 Module"
  ],
  [
    "Diagnostics.html#TACT-E3002",
    "TACT-E3002 Module 挂载层级非法",
    "检查装配根和构造时传入的父实例"
  ],
  [
    "Diagnostics.html#TACT-E3003",
    "TACT-E3003 Device 申请框架调度线程",
    "显式管理 SDK 线程或交由定时 Module 驱动"
  ],
  [
    "Diagnostics.html#TACT-E3004",
    "TACT-E3004 Router 声明独立触发器",
    "由已有执行流同步调用路由器"
  ],
  [
    "Diagnostics.html#TACT-E3005",
    "TACT-E3005 Initial 声明不允许的运行能力",
    "只保留启动职责，持续任务移入 Module"
  ],
  [
    "Diagnostics.html#TACT-E3006",
    "TACT-E3006 要求执行业务的模块没有覆盖 run",
    "实现 void run() override"
  ],
  [
    "Diagnostics.html#TACT-E3007",
    "TACT-E3007 期望覆盖的 run 签名错误",
    "检查大小写、参数、返回类型和 override"
  ],
  [
    "Diagnostics.html#TACT-E3008",
    "TACT-E3008 期望覆盖的 init 签名错误",
    "使用 void init() override"
  ],
  [
    "Diagnostics.html#TACT-E3009",
    "TACT-E3009 装配参数无法构造组件",
    "检查父类型、引用和额外构造参数"
  ],
  [
    "Diagnostics.html#TACT-E3010",
    "TACT-E3010 使用其他非法能力组合",
    "对照组件层级拆分职责"
  ],
  [
    "Diagnostics.html#TACT-E4001",
    "TACT-E4001 约定为同一资源的同名槽声明了不同类型",
    "统一载荷，或为不同资源改名"
  ],
  [
    "Diagnostics.html#TACT-E4002",
    "TACT-E4002 在没有局部存储宿主的层级使用 LocalBus",
    "将句柄移到所属模块或其过程"
  ],
  [
    "Diagnostics.html#TACT-E4003",
    "TACT-E4003 使用只读句柄写入",
    "将写入交给资源写者"
  ],
  [
    "Diagnostics.html#TACT-E4004",
    "TACT-E4004 使用只写句柄读取",
    "声明确实需要的读权限"
  ],
  [
    "Diagnostics.html#TACT-E4005",
    "TACT-E4005 非法升级访问权限",
    "由合法宿主创建权限匹配的句柄"
  ],
  [
    "Diagnostics.html#TACT-E4006",
    "TACT-E4006 明确要求单写者的槽存在多个持续写者",
    "确立唯一写者"
  ],
  [
    "Diagnostics.html#TACT-E4007",
    "TACT-E4007 已证明必需槽没有任何合法来源",
    "检查 Initial、设备回调和其他写者"
  ],
  [
    "Diagnostics.html#TACT-E4008",
    "TACT-E4008 初始值类型与资源声明冲突",
    "修正初值类型和 Topic"
  ],
  [
    "Diagnostics.html#TACT-E4009",
    "TACT-E4009 句柄未绑定或绑定到错误作用域",
    "在 init 中调用 InitBus"
  ],
  [
    "Diagnostics.html#TACT-E5001",
    "TACT-E5001 请求了不支持的参数类型",
    "选用参数系统支持的类型"
  ],
  [
    "Diagnostics.html#TACT-E5002",
    "TACT-E5002 必需键不存在",
    "核对文件和点号路径，可选键使用 get_or"
  ],
  [
    "Diagnostics.html#TACT-E5003",
    "TACT-E5003 实际类型与读取类型不同",
    "按业务确定 int 或 double"
  ],
  [
    "Diagnostics.html#TACT-E5004",
    "TACT-E5004 参数读取器尚未绑定",
    "在 init 中调用 initParam(params)"
  ],
  [
    "Diagnostics.html#TACT-E5005",
    "TACT-E5005 没有可用的参数提供者",
    "检查 YAML 构建选项与 Parameter 装配"
  ],
  [
    "Diagnostics.html#TACT-E5006",
    "TACT-E5006 参数值超出已声明范围",
    "核对文件、键、允许范围和实际值"
  ],
  [
    "Diagnostics.html#TACT-E5007",
    "TACT-E5007 同一键被声明为不同类型",
    "统一各读取者与配置约定"
  ],
  [
    "Diagnostics.html#TACT-E5008",
    "TACT-E5008 运行期更新试图改变原类型",
    "使用与建表时相同的类型调用 set"
  ],
  [
    "Diagnostics.html#TACT-E6001",
    "TACT-E6001 封闭的等待链没有可达的首个事件",
    "由 Timer、设备回调或合法的初始消息启动"
  ],
  [
    "Diagnostics.html#TACT-W1001",
    "TACT-W1001 发送时选中可能昂贵的复制路径",
    "结束所有权时移动，或传 DataHandle"
  ],
  [
    "Diagnostics.html#TACT-W1002",
    "TACT-W1002 大型或复制代价高的载荷反复按值传递",
    "检查实际复制次数"
  ],
  [
    "Diagnostics.html#TACT-W1003",
    "TACT-W1003 高频路径反复创建独立共享块",
    "验证复用已有句柄是否减少分配"
  ],
  [
    "Diagnostics.html#TACT-W1004",
    "TACT-W1004 定时周期低于项目配置的合理下限",
    "核对单位和目标平台唤醒能力"
  ],
  [
    "Diagnostics.html#TACT-W1005",
    "TACT-W1005 SelfTrigger 没有可见的阻塞点",
    "先确认 SDK 是否已阻塞等待"
  ],
  [
    "Diagnostics.html#TACT-W1006",
    "TACT-W1006 独立线程数超过项目预算",
    "同步计算可放入 Process"
  ],
  [
    "Diagnostics.html#TACT-W1007",
    "TACT-W1007 历史槽容量超过存储预算",
    "依据采样率和回查时长估算容量"
  ],
  [
    "Diagnostics.html#TACT-W1008",
    "TACT-W1008 多个写者可能竞争同一资源",
    "区分初值与持续更新"
  ],
  [
    "Diagnostics.html#TACT-W1009",
    "TACT-W1009 全局资源只在单个模块内使用",
    "排除外部读者后评估 LocalBus"
  ],
  [
    "Diagnostics.html#TACT-W1010",
    "TACT-W1010 高频任务依赖同步等待或可靠交付",
    "测量等待时间"
  ],
  [
    "Diagnostics.html#TACT-W1011",
    "TACT-W1011 普通输出端口缺少输入端",
    "若需强制订阅请改用 StrictOutPort，否则可用 has_subscriber 跳过无订阅计算"
  ],
  [
    "Diagnostics.html#TACT-W2001",
    "TACT-W2001 应周期运行的模块长期没有执行",
    "最后一次执行时间、触发源、线程状态"
  ],
  [
    "Diagnostics.html#TACT-W2002",
    "TACT-W2002 执行耗时持续超过配置的周期预算",
    "run 的 P99、最大耗时及阻塞调用"
  ],
  [
    "Diagnostics.html#TACT-W2003",
    "TACT-W2003 预期活跃的输入长期没有更新",
    "上游发布次数、最后发布时间"
  ],
  [
    "Diagnostics.html#TACT-W2004",
    "TACT-W2004 输入跳过的更新比例超过业务阈值",
    "发布速率、消费速率"
  ],
  [
    "Diagnostics.html#TACT-W2005",
    "TACT-W2005 可靠交付等待超过预算",
    "对端是否已执行 take"
  ],
  [
    "Diagnostics.html#TACT-W2006",
    "TACT-W2006 时间戳查询连续未命中",
    "时钟来源、单位和历史窗口"
  ],
  [
    "Diagnostics.html#TACT-W2007",
    "TACT-W2007 收到早于最后写入时刻的时间戳",
    "数据乱序、写者及时间基准"
  ],
  [
    "Diagnostics.html#TACT-W2008",
    "TACT-W2008 高频执行但业务进度长期不变",
    "CPU 占用与有效输出"
  ],
  [
    "Diagnostics.html#TACT-W2009",
    "TACT-W2009 停机等待超过预算",
    "未唤醒的等待点和待回收线程"
  ],
  [
    "Diagnostics.html#TACT-W2010",
    "TACT-W2010 执行间隔或耗时抖动超过预算",
    "分开比较唤醒间隔与处理耗时"
  ]
];
