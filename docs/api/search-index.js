// 按页面章节组织离线搜索数据。
const sections = [
  [
    "Changelog.html",
    "版本日志",
    "Listen InitBus initParam ParamReader 2.0.0 GlobalRead LocalRW TACT-E1005 TACT-E1002 TACT-E6001 TACT-W2004 doctor"
  ],
  [
    "README.html",
    "快速开始",
    "Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic\n            名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： Application → Module | Device | Router | Initial ； Process 只挂 Module，与 Module 不平级。 数据走三条路： 路 用户写的类型 用途 直连 InPort / OutPort Module 之间 1-1 传当前帧。同一 Topic 恰好一对，无记忆 跨 Module 存储 GlobalBus<Type, Topic> * 坐标系、底盘等。带时间戳， at(t) 精确匹配 模块内存储 LocalBus<Type, Topic> * 状态机等。只保留当前值 从 第 01 课 开始，先跑通一帧，再按需选择 数据通信 、 触发机制 和 线程管理 。本地直接打开 docs/api/index.html 可离线浏览和搜索全部文档。 设计约束见 docs/Axioms.md 、 docs/Layers.md 、 docs/Architecture.md 、 docs/Dataflow.md 、 docs/Trigger.md 、 docs/Encapsulation.md 、 docs/Thread.md 。使用 TacT 的业务工程按 docs/ProjectLayers.md 分成 Methods / Modules / Application。 "
  ],
  [
    "README.html#s0",
    "快速开始 / 依赖",
    "依赖 CMake 3.16 或更高 C++20 编译器 线程库 配置时能访问 GitHub（FetchContent 拉取 GoogleTest 1.14.0，只给测试用） 可选：yaml-cpp（ TACT_WITH_YAML ，系统没有则 FetchContent 0.8.0） "
  ],
  [
    "README.html#s1",
    "快速开始 / 构建与测试",
    "构建与测试 本仓库是独立 CMake 工程 tact ，不是给别的工程 add_subdirectory 的子模块。 cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug\ncmake --build build\nctest --test-dir build --output-on-failure\n./build/examples/lesson_01_hello\nxdg-open build/struct/lesson_01_hello.png 示例每秒打印一次，从 ticks=1  增至 ticks=10，约 10 秒后以 0 退出。编译示例时把结构图写到 build/struct/ （Port 实线，GlobalBus 绑定用虚线，初始化写入用橙色箭头；本机有 Graphviz 则同时写出 PNG 和\n            PDF，否则只写 DOT）。CMake configure 不导出图片。关掉： -DTACT_VIEW_STRUCT=OFF 。 可选开关： 选项 默认 作用 TACT_BUILD_EXAMPLES ON 分级教程程序 TACT_BUILD_TESTS ON GoogleTest 与契约编译失败用例 TACT_VIEW_STRUCT ON 编译时写出 build/struct/*.png 与 *.pdf TACT_WITH_YAML ON 预设 Parameter ，需要 yaml-cpp（ tact::yaml ） TACT_SANITIZER 空 GCC / Clang 可选 address （ASan）或 thread （TSan） 用独立构建目录运行并发压力测试。启用消毒器后，CTest 按测试程序分组，普通构建仍逐用例登记。 for san in address thread; do\n  cmake -S . -B \"build-$san\" -DTACT_SANITIZER=\"$san\" -DTACT_VIEW_STRUCT=OFF\n  cmake --build \"build-$san\" --target concurrency_test -j4\n  ctest --test-dir \"build-$san\" -R '^concurrency_test$' --output-on-failure\ndone 契约用例在 ctest 里跑，不在配置阶段 try_compile 。CLion 打开本目录即可。 "
  ],
  [
    "README.html#s2",
    "快速开始 / 目录",
    "目录 tact/tact.hpp     用户总头：一次收齐组件、存储、触发器、端口\ntact/core/        概念：IPort、Bus、Plugin、类型检查\ntact/component/   Application / Module / Process、Initial、Parameter、Server、DataFanout / DataSelector、Device\ntact/port/        InPort / OutPort、RequestPort / ResponsePort\ntact/memory/      GlobalMemory / LocalMemory\ntact/trigger/     Timer、InputTrigger、TaskLoop\nexamples/beginner/       01–06  第一拍、端口和触发\nexamples/intermediate/   07–13  过程、状态与参数\nexamples/advanced/       14–22  路由、服务、设备与扩展\nexamples/systems/        23–28  相机、跟踪、模式切换和自瞄回放\nexamples/debugging/      29–37  编译诊断、数据丢失、停机与隔离\ntests/                   单元、集成、编译失败测试及私有夹具 "
  ],
  [
    "README.html#s3",
    "快速开始 / 分级教程",
    "分级教程 教程目录 提供 37 节中文教程。建议先运行 第一拍 ，再学习 端口配对 。有经验的用户可直接查看 模式切换 或 自瞄回放 。模拟采集无需相机、串口或 GPU。 只学入门课时，在仓库根目录执行以下命令。关闭测试和 YAML 后无需下载 GoogleTest 或 yaml-cpp。 cmake -S . -B build-intro -DTACT_BUILD_TESTS=OFF -DTACT_WITH_YAML=OFF\ncmake --build build-intro --target lesson_02_ports\n./build-intro/examples/lesson_02_ports 首轮输出包含 sample=7 。普通课程的 application.hpp 声明组件与接线， main.cpp 负责运行和验收。开启测试并完整构建后，可以执行 ctest --test-dir build -L tutorial --output-on-failure 。第 29、30 课的错误程序只在独立的诊断测试中编译。 "
  ],
  [
    "README.html#s4",
    "快速开始 / 参数配置",
    "参数配置 第 12 课 演示内嵌 YAML， 第 13 课 演示多个模块读取同一参数表。 第 22 课 演示运行期更新。三课都需要 TACT_WITH_YAML=ON 。运行期改值由业务工程调用 Parameter::set ，框架不绑定调试宿主。 "
  ],
  [
    "Guideline.html",
    "系统设计手册",
    "拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 第 28 课自瞄回放 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 "
  ],
  [
    "Guideline.html#s0",
    "系统设计手册 / 1. 从输出定义一拍",
    "1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例，每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。 设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，不能据此断言硬件已执行 多久以后结果失效？ 由业务给出最大允许帧龄 在输出端复核帧龄，另外规定断流时的超时行为 给延迟留出可测量的预算。 假设某项目要求从采集到记录的 P95 帧龄不超过 20 ms，可以先分配采集与交接 3 ms、检测 10 ms、解算与规划 3 ms、输出 2 ms，剩余 2 ms 吸收抖动。这些数字仅作演算。验收时按帧号配对采集与输出时间，计算每帧差值，再取整体 P95。各阶段的 P95 相加不能代替端到端测量。另报跳帧率，避免遗漏被丢弃的慢帧。 "
  ],
  [
    "Guideline.html#s1",
    "系统设计手册 / 2. 先画一条能运行的链",
    "2. 先画一条能运行的链 下面是示例的逻辑视图。横向箭头是独立的 Port 连接，竖线表示访问同一份全局存储。方括号内的两个过程由 Detector 同步调用。 G1 · GimbalYaw（按帧号查询） 写入 │ │ 读取 │ │ Camera ── RawFrame ──▶ Detector [Solver → Aimer] ── AimCommand ──▶ UartSink 设备回放 输入唤醒处理 接收指令 跟随第 42 帧走一遍，检查每一步由谁推进。 Camera 先以 42 为键写入姿态，再发送第 42 帧。颠倒顺序会让下游有机会先读到图像。 Detector 跳过空输入和重复帧，把观测及帧号传给 Solver。即使观测无效，仍会生成本帧结果。 Solver 用 42 查询姿态。Aimer 生成结果并保留帧号。两步之间通过函数参数传值。 UartSink 读取最新结果。若它落后，记录中可能直接从 41 跳到 43。需要逐条确认的业务应重新选择交付方式。 示例把帧号当成时间键，便于构造精确匹配。真实相机和姿态传感器若各有时钟，需要先确定时钟换算、时间单位和容许误差。默认的精确查询不会自动寻找最近样本。 "
  ],
  [
    "Guideline.html#s2",
    "系统设计手册 / 3. 按等待条件划分组件",
    "3. 按等待条件划分组件 把“谁需要独立等待”写在每个方框旁。第 28 课由 spin() 启动三个模块线程。Replay 每 250 毫秒调用 Camera 回放，Detector 等待 RawFrame，UartSink 等待 AimCommand。Solver 和 Aimer 只消费同一次计算的上一步结果，拆成独立模块会增加两次交接，还要决定中间结果能否被覆盖。 遇到的需求 从哪种设计开始 何时重新考虑 固定节拍取样 Module 配 Timer SDK 已经持有回调线程时改用 Device 新帧到达后处理 Module 配 InputTrigger 多个输入时指定唯一驱动源，其他输入明确时间对齐规则 同一帧内继续计算 普通函数，或由 Module 同步调用的 Process 需要独立频率、阻塞等待或隔离慢消费者时再拆 Module 等待外部重置 Module 配 SignalTrigger 通知不带数据，需要传值时单独设计数据通道 只在启动时提供共享初值 Initial 运行时还要改值时，指定持续负责写入的组件 按已有控制量分发或选择 Router 决策依赖共享状态时，交给 Module 计算控制量 Application 负责组合、初始化和停止组件。数值算法留在 Methods 层，用业务类型定义输入输出。Module 负责连接框架与算法。具体目录建议见 业务工程分层，各组件能力见 组件选型。 "
  ],
  [
    "Guideline.html#s3",
    "系统设计手册 / 4. 给每条连接写清约定",
    "4. 给每条连接写清约定 先填表，再声明端口。表里写不清的地方，通常就是联调时会遇到的歧义。 名称与载荷 写入方 → 读取方 触发与保留方式 缺失或积压时 RawFrame · Frame Camera → Detector 新帧唤醒 Detector，普通 Port 保留最新帧 空输入跳过，重复帧不重算 GimbalYaw · int Camera → Solver GlobalBus，按帧号查历史，不唤醒计算 记录未命中，按项目规定决定是否输出有效结果 AimCommand · Command Detector → UartSink 新指令唤醒 UartSink，普通 Port 保留最新值 可跳过旧结果，接收端检查来源帧号 选择通信方式时，先问数据要保留多久。 同一调用链用函数参数。模块内多个过程共享当前状态时用 LocalBus。跨模块按时间回查时用 GlobalBus。需要唤醒下游处理新数据时用 Port。可靠交付会让发送方等待对端取走数据，双方必须能独立推进。确认取走也不能证明业务执行成功。 估算历史容量。 若姿态每 2 ms 写一份，最晚在采集后 12 ms 查询，期间最多又写入 6 份。包含原样本至少需要 7 个槽。再按实际突发量和调度抖动增加余量。扩容只能缓解淘汰，无法修复时钟不同步或样本尚未到达。 明确有效期。 跨线程保存图像或跨多次读取复用样本时保留共享句柄。不要长期缓存一次读取返回的裸指针。每份可变状态应写明谁负责更新，多个写入方还须约定更新顺序。详见 端口 和 存储。 "
  ],
  [
    "Guideline.html#topic-naming",
    "系统设计手册 / Topic 命名规范",
    "Topic 命名规范 用名字说明传递的内容，把连接关系留给拓扑图。 评审时遮住两端组件名，只看 Topic，读者应能判断这份数据是什么。若只是替换算法、调整线程或重命名组件，数据约定不变就保留原名。 采用 PascalCase，用英文单词和必要的数字。按“业务域 + 数据含义 + 可选限定词”组织，省略没有区分作用的部分。使用 GimbalPose、AimCommand，避免下划线、空格和生僻缩写。 禁止用 AToB 拼接上下游名称。避免把厂商、接口、类名写入 Topic。不要用 Data、Info 或 Msg 代替具体含义，也不要给业务名称追加 Topic、Port、Bus。 同一份载荷有多个出口时，按用途区分。相机图像可分成 AimImage、BuffImage、RecordImage 和 PreviewImage。每路仍有独立的 Topic。若用途相同，优先使用稳定的空间标识，如 FrontImage、RearImage。只有设备编号稳定且确有意义时才使用 Omni0Image、Omni1Image。 Bus 按共享量或状态命名。时间键、更新频率和过期策略写进通信约定。框架已有的固定标识直接复用，例如参数表使用 tact::ParamTopic，避免单独修改消费端。 数据类别 示例 名称要回答的问题 图像与观测 RawImage、ArmorObservations、BuffObservations 是原始输入，还是某类观测结果？ 跟踪结果分支 TrackedTarget、TelemetryTarget、DebugTarget 同一目标用于规划、遥测还是调试？ 控制量 ImageRouteMask、CommandSelection 是分发掩码，还是选路索引？ 请求与响应 DoubleRequest、DoubleResponse 请求执行什么操作，哪条是回复？ 共享与局部状态 GimbalPose、ChassisState、AimTrackerState 读取的是哪一份状态？ 命名风格由评审把关。编译期 Topic 区分大小写，改名会改变类型。迁移时同步更新发送端、接收端、输入触发器、路由模板和测试。对同一应用中的每个 Port Topic，使用接线检查确认恰好一入一出、载荷类型一致、交付方式匹配。Bus 可以有多个访问者。 "
  ],
  [
    "Guideline.html#s5",
    "系统设计手册 / 5. 面对新需求，改哪一层",
    "5. 面对新需求，改哪一层 "
  ],
  [
    "Guideline.html#s6",
    "系统设计手册 / 增加一个耗时的录像分支",
    "增加一个耗时的录像分支 给相机增加独立输出，使用新的 Topic 连接 Recorder。两路可以共享同一帧的只读句柄，每条 Wire 仍然只有一对端点。让 Recorder 独立等待，主动把录像处理放慢，再比较检测链的 P95 帧龄和录像跳帧数。参考 第 14 课。 如果录像必须逐帧完整，普通覆盖端口不能满足要求。先测持续写盘吞吐量并决定过载时允许阻塞谁。直接在采集线程等待录像确认，会把写盘延迟传给检测分支。 "
  ],
  [
    "Guideline.html#s7",
    "系统设计手册 / 增加模式切换与多路合并",
    "增加模式切换与多路合并 参考 第 26 课，由 ModeSource 在定时线程内依次发布掩码和选择索引，DataFanout 负责分发，DataSelector 负责选择输出。Router 没有独立线程，设计图中需要写出谁调用它。 切换时要特别检查旧结果。若业务不允许上一模式的结果进入新模式，可在输入和结果中携带模式代号及切换序号，输出前核对。用“切换后旧分支才返回”验证这条规则。 "
  ],
  [
    "Guideline.html#s8",
    "系统设计手册 / 替换为带回调的设备",
    "替换为带回调的设备 将 SDK 循环归给 Device。回调只发布本设备的数据，下游 Module 等待输入。启动期间要避免消费者尚未就绪时收到不可丢失的数据。停机时先阻止新回调，再解除阻塞、等待已有回调返回，最后释放它们仍可能访问的对象。参考 第 18 课。 "
  ],
  [
    "Guideline.html#s9",
    "系统设计手册 / 6. 先验证正确性，再测并发",
    "6. 先验证正确性，再测并发 在仓库根目录运行以下命令。依赖和可选构建项见 快速开始。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_28_auto_aim ./build/examples/lesson_28_auto_aim 首组输出为 correction=10 valid=1 invalid=2。第 42 帧命中姿态，第 43 帧缺少姿态，第 44 帧没有目标。重复发送第 44 帧不会增加计数。默认运行 10 组，最后累计 10 条有效指令和 20 条无效指令。设备回调与停机示例见 第 18 课 与 第 34 课。 验收场景 怎么制造 应观察什么 正常与无目标帧交替 回放已知帧号和有效标志 输出能追溯到输入，无效帧不沿用上一帧有效标志 姿态缺失 跳过一条指定时间键的写入 未命中计数增加，业务执行约定的降级动作 下游过慢 人为延长一个消费者的处理时间 覆盖链出现可解释的跳帧，关键链延迟仍在预算内 输入中断 停止图像发布，保持应用运行 独立的超时检测能发现断流，旧结果按约定失效 等待中停机 在没有新输入时请求停止 等待者退出，设备和框架线程均已回收，无销毁后访问 示例与部署的差距。 当前 Solver 在姿态或观测缺失时返回空，Aimer 仍发出带原帧号的无效指令。启动时写入的初值不会补上这次按帧号的查询。断流时输入触发模块可能不再运行，超时检测应由仍能运行的接收端或独立周期任务承担。上表是建议的验收计划。 "
  ],
  [
    "Guideline.html#s10",
    "系统设计手册 / 7. 可复制的设计评审模板",
    "7. 可复制的设计评审模板 每个新功能填一份。若仍有未确定的阈值，写清测量方法、负责人和决定时间。 项目 待填写内容 一拍的定义 起点事件、完成事件、输入与输出的关联标识 时延与吞吐 目标频率、最大帧龄、P95 预算、允许跳帧率、测量窗口 组件与线程 每个组件的职责、等待条件、调用者、线程归属 通信约定 Topic 的业务含义、载荷、生产者、消费者、覆盖或确认策略 状态与时间 写入责任、时钟基准、单位、历史容量、样本未命中策略 生命周期 初始化依赖、首帧就绪条件、停机唤醒、回收顺序 故障与验收 故障注入方法、预期结果、日志字段、通过阈值 评审时让一位没有参与实现的同学沿图追踪一帧，再让他解释“下一帧永远不来时，谁会发现并处理”。两个问题都能从设计中得到明确答案，再进入实现。画图约定见 StructView 绘图规范。 "
  ],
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
    "Encapsulation.html",
    "装配一个应用",
    "以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 组件与装配 。  "
  ],
  [
    "Encapsulation.html#s0",
    "装配一个应用 / 1. 声明组件",
    "1. 声明组件 在 Application 中依次放入相机、检测和录制模块。模块构造时接收父应用，登记各自的端口。相机向检测和录制分别输出一条线，两路可以独立消费。 "
  ],
  [
    "Encapsulation.html#s1",
    "装配一个应用 / 2. 绑定状态",
    "2. 绑定状态 在初始化阶段绑定共享的云台姿态和检测模块内部的状态机。共享初值应先于消费者准备好。检测模块把姿态传给解算过程，算法本身只接收业务数据。 "
  ],
  [
    "Encapsulation.html#s2",
    "装配一个应用 / 3. 验证一帧",
    "3. 验证一帧 先同步运行一次，确认检测和录制看到同一帧。再切换为连续运行，观察较慢的录制分支是否影响检测。停机时按 线程管理 回收设备和框架线程。 "
  ],
  [
    "Encapsulation.html#s3",
    "装配一个应用 / 继续阅读",
    "继续阅读 端口配对源码 端口与可靠交付 数据流机制 "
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
    "Tutorial01.html",
    "01 运行第一拍",
    "Host 是组件共享的父类型。 using Application = tact::Application<Heartbeat> 声明整个应用。创建 app 时，框架自动构造 Heartbeat。入口通过 app.getComponent<Heartbeat>() 取得同一个实例。 预计 5 分钟 · 准备工作 CMake 3.16+、C++20 和线程库 相关参考 沿着数据读代码 找到 Heartbeat 的 ticks，确认构造后的初值为 0。 执行 init 和 spin，观察每次 Timer 唤醒时 Heartbeat::run 如何更新计数。 完整示例代码 main 调用一次 app.spin() 后等待。Heartbeat 在线程中每秒醒来一次，第 10 拍调用 request_stop()，框架回收线程后 spin() 返回。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_01_hello ./build/examples/lesson_01_hello 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 ticks=1 ticks=2 … ticks=9 ticks=10 动手实验 把定时周期改成 500 毫秒，比较完成 10 拍的用时。 排错提示 只调用 init 会得到 0。初始化负责准备资源，业务计算要等到调度时才开始。"
  ],
  [
    "Tutorial02.html",
    "02 发布与接收",
    "预计 5 分钟 · 准备工作 01 运行第一拍 相关参考 沿着数据读代码 在 Source 声明 OutPort，在 Receiver 声明 InPort。两端使用相同的 int 和 RawSample。 注意 Application<Receiver, Source> 把接收端写在前面。框架解析 RawSample 的端口方向，仍先构造 Source。Source 发送 7。Receiver 先检查 get 返回的指针，再把值复制到 result。尝试从 Application 的类型列表中去掉 Receiver，重新编译并查找 TACT-E1002。 完整示例代码 Source 用 Timer 每秒发送一个递增样本。Receiver 的 Listen 等待 RawSample 更新，读到 16 时请求停机。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_02_ports ./build/examples/lesson_02_ports 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 sample=7 sample=8 … sample=15 sample=16 动手实验 把发送值改成 12，检查输出和验收条件。 排错提示 每个 Topic 必须恰好一进一出。需要多个消费者时看第 14、15 课。"
  ],
  [
    "Tutorial03.html",
    "03 周期触发",
    "预计 5 分钟 · 准备工作 01 运行第一拍 相关参考 沿着数据读代码 找到 Timer<100>，默认周期单位为毫秒。用 time 运行程序，观察运行时长。 每 10 拍打印一次，计数达到 100 时，请求父应用停机。spin 返回后再读计数，避免和模块线程并发访问。 完整示例代码 Timer 每次等待 100 毫秒，模块每 10 拍报告一次。用 --fast 将停止条件从 100 拍改为 10 拍。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_03_timer ./build/examples/lesson_03_timer 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 ticks=10 ticks=20 … ticks=90 ticks=100 动手实验 把周期从 100 毫秒改成 50 毫秒，比较耗时和拍数。 排错提示 spin_once 不会等待定时器。操作系统调度也可能延长周期，验收时只检查拍数。"
  ],
  [
    "Tutorial04.html",
    "04 按输入唤醒",
    "预计 5 分钟 · 准备工作 02 发布与接收 相关参考 沿着数据读代码 让定时源发布 RawSample，并在接收端用同一 Topic 声明 Listen 与 InPort。 运行 spin。接收线程随新样本唤醒，从 7 开始每隔 10 个值报告一次，读到 106 或更大值时请求停机。 完整示例代码 Source 每 100 毫秒发布一个新值。Receiver 阻塞等待 RawSample 的更新，每隔 10 个值打印一次。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_04_input_trigger ./build/examples/lesson_04_input_trigger 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 received=7 received=17 … received=87 received=97 动手实验 调大源的周期，观察接收端何时退出。 排错提示 驱动 Topic 必须有对应输入。门铃表明有更新，多次更新可能只读到最新值。"
  ],
  [
    "Tutorial05.html",
    "05 串联三级管线",
    "预计 5 分钟 · 准备工作 02 发布与接收 相关参考 沿着数据读代码 先沿 RawSample 找到校准模块，再沿 CalibratedSample 找到接收端。两条线分别做一对一检查。 沿输入事件追踪首帧，原始值 7 减去零偏 2，接收端得到 5。 完整示例代码 Source、Calibrator 和 Receiver 分别在线程中运行。只有源头使用 Timer，后两级各由上一级发布的数据唤醒。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_05_pipeline ./build/examples/lesson_05_pipeline 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 calibrated=5 calibrated=6 … calibrated=13 calibrated=14 动手实验 交换校准与接收组件的声明顺序，确认首个输出仍为 5。 排错提示 如果下游一直等待，检查 Listen 的 Topic 和上游实际发送的 Topic 是否一致。"
  ],
  [
    "Tutorial06.html",
    "06 导出系统结构",
    "预计 5 分钟 · 准备工作 05 串联三级管线 相关参考 沿着数据读代码 在 init 之后导出 struct_for_view，依次检查根节点、children 和 links。 在 JSON 中查找 RawSample，对照 from、to 与组件 id。点击结构图查看这条 Wire 的两个端点。 完整示例代码 先导出结构，再进入 spin()。对照 RawSample 的连线，观察定时源和接收线程如何持续传递样本。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_06_structure ./build/examples/lesson_06_structure 先输出包含 RawSample 的结构 JSON。默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 sample=7 sample=8 … sample=15 sample=16 动手实验 打开生成的结构图，沿 RawSample 找到两个端点。 排错提示 id 只在当前导出中有效。跨版本比对时还要查组件名、作用域与 Topic。"
  ],
  [
    "Tutorial07.html",
    "07 拆分同步过程",
    "预计 10 分钟 · 准备工作 05 串联三级管线 相关参考 沿着数据读代码 找到 Detector 持有的 Correct。构造时传入父模块，过程本身无需声明端口。 在 run 中直接调用 offset。用像素 327 减去中心 320，偏移量为 7。 完整示例代码 Timer 每秒唤醒 Detector。Correct 和 Detector 共用线程，offset 返回后本拍才结束。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_07_process ./build/examples/lesson_07_process 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 offset=7 offset=8 … offset=15 offset=16 动手实验 把输入改成 310，观察偏移方向。 排错提示 Process 不会自动执行。若结果始终为零，检查父模块是否调用了它。"
  ],
  [
    "Tutorial08.html",
    "08 共享模块内状态",
    "预计 10 分钟 · 准备工作 07 拆分同步过程 相关参考 沿着数据读代码 核对 Tracker 和 Count 的 InitBus(state)。两处使用相同载荷、主题和宿主。 第一拍通过 get_or 取得初值 0，第二拍读取上次写入的 1。第 20 拍由模块读回 20。 完整示例代码 每 500 毫秒唤醒一次 Tracker。Count 通过 LocalBus 读写同一个计数，20 拍后停机。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_08_local_bus ./build/examples/lesson_08_local_bus 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 count=1 count=2 … count=19 count=20 动手实验 新增一个 Tracker，验证两个模块的计数互不影响。 排错提示 只有同一个模块内的同名局部槽才共享。图上只显示一个槽位，不向 Process 接线。"
  ],
  [
    "Tutorial09.html",
    "09 跨模块共享姿态",
    "预计 10 分钟 · 准备工作 05 串联三级管线 相关参考 沿着数据读代码 在 Imu 和 Aim 中绑定 GimbalYaw。将读者声明为 GlobalRead，限制其修改权限。 按顺序写入时间键 1、偏航值 15，再通过 latest 查询。对照第 8 课查看全局槽位置。 完整示例代码 Imu 写入 GlobalBus 后发送 PoseReady。Aim 被唤醒后用 latest 读取最新姿态，通知只负责唤醒。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_09_global_bus ./build/examples/lesson_09_global_bus 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 yaw=15 yaw=16 … yaw=23 yaw=24 动手实验 交换 Application 中两个类型的顺序，确认 Aim 仍会等到 PoseReady 才读取姿态。 排错提示 创建总线不会自动产生样本。首次写入前 latest 可能返回空指针。"
  ],
  [
    "Tutorial10.html",
    "10 写入初值",
    "预计 10 分钟 · 准备工作 09 跨模块共享姿态 相关参考 沿着数据读代码 检查 Home::init 如何调用 init_memory，在时间键 0 写入偏航值 8。 查看结构图上的橙色 WRITE 箭头。应用进入第一拍时，Aim 已能读取初始姿态。 完整示例代码 Home 只在 init 时写入 8。Aim 每秒更新一次目标角度，观察偏差从 0 增至 9。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_10_initial ./build/examples/lesson_10_initial 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 initial=8 error=0 initial=8 error=1 … initial=8 error=8 initial=8 error=9 动手实验 从 Application 的类型列表删去 Home，检查缺失分支和结构图。 排错提示 初始化组件应声明在需要初值的组件之前。只绑定总线不会写入初值。"
  ],
  [
    "Tutorial11.html",
    "11 按时间戳查历史",
    "预计 10 分钟 · 准备工作 09 跨模块共享姿态 相关参考 沿着数据读代码 为同一条总线依次插入时间键 10 和 20，对应值 12 和 24。 用 at 查询 10，先判断可选结果再读句柄。把它和最新值 24 对比。 完整示例代码 Imu 写入两条姿态，再通过 FrameTime 发送较早的时间键。Aim 按这个键读取历史值，下一轮两个时间键都增加 20。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_11_timestamp ./build/examples/lesson_11_timestamp 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 historical=12 time=10 historical=32 time=30 … historical=172 time=170 historical=192 time=190 动手实验 把查询时间改为 11，对照 latest 与 at 的区别。 排错提示 at 采用精确匹配。确认时间单位和时钟一致，不要自动把最新姿态当作拍摄时的姿态。"
  ],
  [
    "Tutorial12.html",
    "12 读取 YAML 参数",
    "预计 10 分钟 · 准备工作 10 写入初值 · yaml-cpp 相关参考 沿着数据读代码 找到 componentArgs 传入的 YAML 字符串。Application 将宿主和配置一并传给 Parameter 的构造函数，再创建 Gain。 在 init 中调用 initParam(params)，在 run 中用 params.get<int>(\"gain\") 读出增益。 完整示例代码 Gain 每秒从参数表读取增益。输入从 1 增至 10，放大后的结果从 3 增至 30。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON -DTACT_WITH_YAML=ON cmake --build build --target lesson_12_parameter ./build/examples/lesson_12_parameter 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 gain=3 scaled=3 gain=3 scaled=6 … gain=3 scaled=27 gain=3 scaled=30 动手实验 将 gain 改成小数，检查读取类型是否仍然匹配。 排错提示 没有换行的字符串会被当作文件路径。找不到目标时检查 TACT_WITH_YAML。"
  ],
  [
    "Tutorial13.html",
    "13 共享分组配置",
    "预计 10 分钟 · 准备工作 12 读取 YAML 参数 · yaml-cpp 相关参考 沿着数据读代码 展开 camera 和 tracker 两个分组，找到 camera.exposure 与 tracker.threshold。 两个读者各自绑定 ParamTopic。确认图上只有一张参数表，并核对输出的 8 和 4。 完整示例代码 Camera 每秒发布曝光值，Tracker 收到 Exposure 后读取阈值。分数从 0 增至 9，达到 4 时 visible 变为 1。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON -DTACT_WITH_YAML=ON cmake --build build --target lesson_13_configuration ./build/examples/lesson_13_configuration 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 exposure=8 threshold=4 score=0 visible=0 exposure=8 threshold=4 score=1 visible=0 … exposure=8 threshold=4 score=8 visible=1 exposure=8 threshold=4 score=9 visible=1 动手实验 修改 camera.exposure，确认跟踪阈值保持不变。 排错提示 键名区分层次。用 exposure 直接访问嵌套键会查找失败。"
  ],
  [
    "Tutorial14.html",
    "14 显式多路输出",
    "预计 15 分钟 · 准备工作 02 发布与接收 相关参考 沿着数据读代码 将相同帧号分别发布到 PreviewFrame 和 RecordFrame，两路载荷类型都为 int。 顺着每个 Topic 找到唯一的消费者。检查两路是否都从 42 开始同步递增。 完整示例代码 Camera 每 900 毫秒向两个端口写入相同帧号。两个接收线程独立唤醒，同一帧的两行输出顺序可能互换。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_14_outputs ./build/examples/lesson_14_outputs 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 preview=42 record=42 … preview=51 record=51 动手实验 停止发送 RecordFrame，确认预览仍更新。 排错提示 同一 Topic 连接两个接收端会破坏一对一契约，即使载荷完全相同。"
  ],
  [
    "Tutorial15.html",
    "15 按掩码分发",
    "预计 15 分钟 · 准备工作 14 显式多路输出 相关参考 沿着数据读代码 按模板参数顺序给预览和录像分配第 0 位和第 1 位。第一拍 mask 为 1。 第二拍切换到 2。预览保留第 1 帧，录像收到第 2 帧。对比第 14 课的两次显式发送。 完整示例代码 FrameSource 每 475 毫秒发布帧号和掩码，再同步调用 split.run()。奇数帧唤醒预览线程，偶数帧唤醒录像线程。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_15_fanout ./build/examples/lesson_15_fanout 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 preview=1 record=2 … preview=19 record=20 动手实验 第二拍将 mask 改为 3，检查预览是否也收到第 2 帧。 排错提示 关闭分支不会清空下游旧槽。读到值时仍需确认帧号有没有更新。"
  ],
  [
    "Tutorial16.html",
    "16 动态选择输入",
    "预计 15 分钟 · 准备工作 15 按掩码分发 相关参考 沿着数据读代码 检查选择器的输入顺序，MainFrame 排在 BackupFrame 前面。 用索引 0、1 连续运行两拍，SelectedFrame 从 10 切换到 20。 完整示例代码 ModeSource 每 500 毫秒更新两路输入和选择索引，再调用 select.run()。Receiver 只在 SelectedFrame 更新时运行。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_16_selector ./build/examples/lesson_16_selector 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 main=10 backup=20 main=11 backup=21 … main=18 backup=28 main=19 backup=29 动手实验 将第一拍的索引改为 2，观察选路失败时接收线程是否被唤醒。 排错提示 index 是下标，mask 是位集合。越界时本拍没有新输出，旧值可能仍可读。"
  ],
  [
    "Tutorial17.html",
    "17 请求与回复",
    "预计 15 分钟 · 准备工作 04 按输入唤醒 相关参考 沿着数据读代码 沿 ExposureRequest 找到服务端。客户端发送 100，服务端在 serve 中将曝光上限设为 80。 用 spin 启动两个独立线程。服务端取走请求并回复，客户端收到 ExposureReply 后才发送下一条请求。请求值在 100 和 50 之间交替，收到 100 条回复后停机。 完整示例代码 Client 用 Timer 驱动请求，ExposureServer 等待请求端口的更新。客户端每次只保留一个未完成请求。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_17_service ./build/examples/lesson_17_service 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 reply=1 applied=80 reply=2 applied=50 … reply=91 applied=80 reply=92 applied=50 动手实验 把请求值改为 50，观察服务端是否仍会限幅。 排错提示 deliver 会等待对端 take。用单线程 spin_once 串行推进双方会卡在第一次交付。"
  ],
  [
    "Tutorial18.html",
    "18 接入设备回调",
    "预计 15 分钟 · 准备工作 04 按输入唤醒 相关参考 沿着数据读代码 将 SDK 回调适配成 Camera::on_frame，设备只向 RawFrame 发送帧号。 通过 spin 启动模拟设备和接收模块。设备回调在定时模块线程执行，接收端由 Listen 唤醒。 完整示例代码 SimulatedSdk 每秒调用一次设备回调。Camera 发布 RawFrame，Receiver 在自己的线程中等待输入。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_18_device ./build/examples/lesson_18_device 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 frame=42 frame=43 … frame=50 frame=51 动手实验 在回调前等待 50 毫秒，检查接收端是否仍能被唤醒。 排错提示 框架不会为 Device 自动创建采集线程。销毁设备前先终止并回收外部任务。"
  ],
  [
    "Tutorial19.html",
    "19 无载荷唤醒",
    "预计 15 分钟 · 准备工作 03 周期触发 相关参考 沿着数据读代码 事件线程每秒对 Reset 调用 notify，等待中的模块被唤醒后累计复位次数。 Reset 处理第 10 次通知后请求停止。整个过程无需为通知额外定义数据端口。 完整示例代码 PulseSource 和 Reset 各有一个线程。前者每秒通知一次，后者平时阻塞在 Signal 上。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_19_signal ./build/examples/lesson_19_signal 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 resets=1 resets=2 … resets=9 resets=10 动手实验 在 spin 前连续通知两次，观察 pending 标记的合并行为。 排错提示 Signal 保存待处理标志，不能用于逐条计数或传递载荷。"
  ],
  [
    "Tutorial20.html",
    "20 自定义触发条件",
    "预计 15 分钟 · 准备工作 19 无载荷唤醒 相关参考 沿着数据读代码 从 Signal 派生 PairTrigger。只允许一个事件源修改脉冲计数。 第一次 pulse 只增加计数，第二次调用 notify。每轮提交一对脉冲，观察 Capture 累计采集次数。 完整示例代码 PulseSource 每 500 毫秒调用一次 pulse()。Capture 每两个脉冲醒来一次，10 次采集后请求停机。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_20_custom_trigger ./build/examples/lesson_20_custom_trigger 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 captures=1 captures=2 … captures=9 captures=10 动手实验 将阈值和提交的脉冲数量一同改为 3。 排错提示 脉冲不足时线程会持续等待。试验时保留超时或外部停机路径。"
  ],
  [
    "Tutorial21.html",
    "21 组合自定义插件",
    "预计 15 分钟 · 准备工作 07 拆分同步过程 相关参考 沿着数据读代码 从 Plugin 的模板参数找出父组件、Initial 层和诊断能力 Diagnostic。 在 init 中递增 boots。对照第 1 课，观察 Heartbeat 每轮加一，而 Probe 的 boots 始终为 1。 完整示例代码 Probe 在初始化时运行一次。Heartbeat 由 Timer 驱动，两个组件的生命周期可以从 boots 和 ticks 看出。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_21_plugin ./build/examples/lesson_21_plugin 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 boots=1 ticks=1 … ticks=9 ticks=10 动手实验 查看结构图，确认 Probe 没有独立线程或端口。 排错提示 自定义 mixin 不会改变层级约束，Initial 无法持有框架线程。"
  ],
  [
    "Tutorial22.html",
    "22 运行期调参",
    "预计 10 分钟 · 准备工作 13 共享分组配置 · yaml-cpp 相关参考 沿着数据读代码 第一拍中，Parameter 已经从 YAML 加载整数 gain。Update 暂不改值，Monitor 通过只读句柄读到 3。 第二拍中，Update 调用 parameters_.set(\"gain\", 7) 发布新快照。随后 Monitor 重新读取参数表，得到 7。这里由单个写者串行更新，源配置保持不变。 完整示例代码 Update 每 500 毫秒先更新参数再发送 GainVersion，Monitor 收到通知后读取快照。基准增益为 3，新值从 7 递增到 16。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON -DTACT_WITH_YAML=ON cmake --build build --target lesson_22_live_parameters ./build/examples/lesson_22_live_parameters 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 before=3 after=7 before=3 after=8 … before=3 after=15 before=3 after=16 动手实验 交换 Update 与 Monitor 的声明顺序，保留 Parameter 在首位。检查通知到达后读者能否取得新快照。 排错提示 set 只能修改已有键，并且新值类型必须与初始化时相同。如果仍读到 3，检查是否复用了上一次读取的旧值。"
  ],
  [
    "Tutorial23.html",
    "23 采集、预览与录像",
    "预计 20 分钟 · 准备工作 15 按掩码分发 相关参考 沿着数据读代码 在设备回调中发布第 41 帧，设置 mask 为 3，同时打开预览和录像。 第 42 帧只开放预览。检查预览前进到 42，录像仍停在 41。 完整示例代码 FrameSource 每 475 毫秒调用相机回调并设置掩码，再同步执行分发。预览接收所有帧，录像只接收奇数帧。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_23_camera ./build/examples/lesson_23_camera 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 record=41 preview=41 … record=59 preview=60 动手实验 关闭录像后再输入一帧，比较两路帧号。 排错提示 录像分支当前保存的是帧号。实际录像还要选择缓存、丢帧和磁盘写入策略。"
  ],
  [
    "Tutorial24.html",
    "24 同步图像与姿态",
    "预计 20 分钟 · 准备工作 11 按时间戳查历史 相关参考 沿着数据读代码 每轮先运行 Imu，首轮写入时间键 10 和 20，下一轮两个键均增加 20。 首轮回放时间键 10 和 11。第一帧取到 12，第二帧没有精确匹配，计数增加一次。 Application<Camera, Fusion, Imu> 包含全部三个直接组件。Imu 用 Depends<Camera> 声明依赖，调用 getComponent<Camera>() 取得相机。把 Imu 移到类型列表首位，Camera 仍会先构造。删掉 Depends 声明并保留调用，观察编译器提示。 完整示例代码 Imu 每 500 毫秒调用一次相机回调。Fusion 由 RawFrame 唤醒，按帧号检索姿态，每两帧报告一次匹配值和累计缺失次数。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_24_fusion ./build/examples/lesson_24_fusion 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 yaw=12 misses=1 yaw=32 misses=2 … yaw=172 misses=9 yaw=192 misses=10 动手实验 将第二帧改为 20，验证两帧均能对齐。 排错提示 若未命中后仍沿用上一帧角度，会把陈旧数据误当成同步结果。"
  ],
  [
    "Tutorial25.html",
    "25 检测与连续跟踪",
    "预计 20 分钟 · 准备工作 08 共享模块内状态 相关参考 沿着数据读代码 首组按顺序输入亮度 60、70、0。Detector 将高于 50 的样本转换为可见标志。 Tracker 通过 Count 累积连续命中。两次命中锁定，最后一次丢失清零。 完整示例代码 Replay 每 333 毫秒提交一帧。Detector 和 Tracker 分别等待 RawFrame 和 TargetVisible。每组三帧，首帧分数逐组减 2，第 6 组起无法连续命中。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_25_tracking ./build/examples/lesson_25_tracking 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 locked=1 after_loss=0 locked=1 after_loss=0 … locked=0 after_loss=0 locked=0 after_loss=0 动手实验 输入 60、0、70，确认非连续命中不会锁定。 排错提示 本课每个输入只推进一次。重复调度旧帧会重复计数，第 28 课演示如何去重。"
  ],
  [
    "Tutorial26.html",
    "26 切换自瞄与能量机关",
    "预计 20 分钟 · 准备工作 16 动态选择输入 相关参考 沿着数据读代码 沿 RawFrame 分发到 AimFrame 和 BuffFrame，先用 mask 1 和 index 0 运行自瞄支路。 第二拍同时切到 mask 2 和 index 1。两种模拟计算分别得到 1 × 10 和 2 × 100。 完整示例代码 ModeSource 每 500 毫秒切换模式，在同一线程内完成分发、选中支路的计算与合并。Receiver 在另一个线程等待 SelectedCommand。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_26_mode_switch ./build/examples/lesson_26_mode_switch 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 aim=10 buff=200 aim=30 buff=400 … aim=170 buff=1800 aim=190 buff=2000 动手实验 只改 index 不改 mask，检查另一支路是否有本帧结果。 排错提示 只切换一条控制线可能选到没更新的分支。真实控制应校验命令帧号和模式。"
  ],
  [
    "Tutorial27.html",
    "27 并行双相机",
    "预计 20 分钟 · 准备工作 18 接入设备回调 相关参考 沿着数据读代码 左右相机在各自的 jthread 中发布 LeftFrame 和 RightFrame，两个生产者互不共享端口。 等待两次回调都结束后再配对。只有左右帧号一致才返回该帧号。 完整示例代码 StereoSource 每秒并发模拟两次设备回调。两个回调都结束后才用 notify 唤醒 Stereo，避免只到一侧就配对。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_27_stereo ./build/examples/lesson_27_stereo 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 paired=42 paired=43 … paired=50 paired=51 动手实验 将右相机帧号改为 43，确认拒绝跨帧配对。 排错提示 join 只保证两个回调结束。真实相机还要校准时钟、选择容差并限制等待时间。"
  ],
  [
    "Tutorial28.html",
    "28 装配完整自瞄回放",
    "预计 20 分钟 · 准备工作 24 同步图像与姿态 相关参考 沿着数据读代码 从 Camera::replay 跟踪第 42 帧。先写姿态 3，再发送像素坐标 327。Solver 查同帧姿态，Aimer 得到 327 − 320 + 3 = 10。 第 43 帧缺失姿态，第 44 帧不可见，两次都发无效指令。再次调度时检查 ProcessedFrame，避免重复计数。 完整示例代码 Replay 每 250 毫秒提交一次回调。每组包含三帧和一次末帧重发。Detector 等待 RawFrame，UartSink 等待 AimCommand，重复帧在检测端被过滤。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_28_auto_aim ./build/examples/lesson_28_auto_aim 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 correction=10 valid=1 invalid=2 correction=11 valid=2 invalid=4 … correction=18 valid=9 invalid=18 correction=19 valid=10 invalid=20 动手实验 补齐第 43 帧姿态，并把第 44 帧改为可见，核对有效计数。 排错提示 初始姿态不能替代缺失的同帧姿态。检查输出的帧号、有效位和计数，不能只看修正量。"
  ],
  [
    "Tutorial29.html",
    "29 排查载荷类型不一致",
    "预计 10 分钟 · 准备工作 02 发布与接收 相关参考 沿着数据读代码 对照正常版本的 Source 与 Receiver，再打开错误版本 WrongReceiver。 单独执行语法检查，主诊断是 [TACT-E1005] 。同一 RawSample 两端分别是 int 与 double。把接收端改回 int 后再次检查，命令应成功。 完整示例代码 正常版本用 Timer 发送样本，Receiver 等待 RawSample。错误版本只用于编译诊断。 运行入口 · main.cpp 组件定义 · application.hpp 错误示例（预期编译失败） · broken.cpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_29_payload ./build/examples/lesson_29_payload 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 sample=7 sample=8 … sample=15 sample=16 动手实验 单独编译 broken.cpp，将 double 改成 int 后重试。 c++ -std=c++20 -I. -fsyntax-only examples/debugging/29_payload/broken.cpp 这条命令应失败。诊断中查找 [TACT-E1005] 。练习结束后恢复错误版本，保留诊断测试。 排错提示 先看 Application 实例化时给出的 TACT-E1005，再看模板展开。只改变量名不会改变载荷类型。"
  ],
  [
    "Tutorial30.html",
    "30 排查重复输出",
    "预计 10 分钟 · 准备工作 14 显式多路输出 相关参考 沿着数据读代码 先数 MainFrame 和 BackupFrame 的发送与接收端。正确版本每个 Topic 各有一对端点。 检查错误版本中重复的 MainFrame。把校验列表的 Duplicate 换成 Backup 后再次编译。 完整示例代码 两个定时源各自每秒发布一帧，主路为奇数，备路为偶数。两个接收线程都读到各自的末帧后才请求停机，输出顺序可能变化。 运行入口 · main.cpp 组件定义 · application.hpp 错误示例（预期编译失败） · broken.cpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_30_duplicate ./build/examples/lesson_30_duplicate 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 main=1 backup=2 … backup=20 main=19 动手实验 单独编译 broken.cpp，数出同一个 Topic 上的生产者。 c++ -std=c++20 -I. -fsyntax-only examples/debugging/30_duplicate/broken.cpp 这条命令应失败。主诊断是 [TACT-E1003] （同一 Topic 有多个输出）。Archive 仍监听 BackupFrame，日志里可能还有 [TACT-E1001] 。先把第二个生产者改回 BackupFrame，再确认两路都有消费者。练习结束后恢复错误版本，保留诊断测试。 排错提示 多生产者不能靠共用 Topic 合并。需要运行时选一路时使用 DataSelector。"
  ],
  [
    "Tutorial31.html",
    "31 复现覆盖和跳帧",
    "预计 10 分钟 · 准备工作 02 发布与接收 相关参考 沿着数据读代码 比较两个 Timer 的周期，估算每次读取之间相机会发布多少帧。 用当前帧号减去上次帧号再减一，得到 skipped。开启运行统计后，框架从第二次消费起检查累计跳过比例。系统调度会影响具体数值。这是普通端口覆盖，不是接线错误。 完整示例代码 Camera 每 180 毫秒发布一帧。Receiver 每秒采样一次，故意使用较慢的 Timer，观察最新帧号和跳过的帧数。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON -DTACT_RUNTIME_STATS=ON -DTACT_DIAGNOSTICS=DEBUG cmake --build build --target lesson_31_slow_consumer ./build/examples/lesson_31_slow_consumer 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 latest=5 skipped=0 [TACT-W2004] 跳过更新比例超过 max_skip_ratio: RawFrame latest=10 skipped=4 动手实验 缩短接收端周期，比较 skipped 的变化。累计跳过比例回落到 10% 以下后，再次超标才会重新告警。第一帧之前的更新不计入跳过量。 排错提示 普通端口只保留最新值，跳帧告警不表示装配失败。若每条都必须确认，应重新评估可靠交付与阻塞成本。"
  ],
  [
    "Tutorial32.html",
    "32 处理数据尚未到达",
    "预计 10 分钟 · 准备工作 09 跨模块共享姿态 相关参考 沿着数据读代码 在 Aim::init 中绑定 GimbalYaw，检查首次写入之前的空槽。 检查第一次 PoseReady 通知后读取值是否恢复为 15。 完整示例代码 Aim 在初始化时检查空槽。应用启动后，Imu 先写入姿态再发送 PoseReady，唤醒 Aim 读取新值。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_32_missing ./build/examples/lesson_32_missing 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 missing=1 recovered=15 missing=1 recovered=16 … missing=1 recovered=23 missing=1 recovered=24 动手实验 删除写入步骤，确认接收端仍然走缺失分支。 排错提示 空槽访问 value 会抛出异常。允许延迟启动时使用 latest 并检查返回值。"
  ],
  [
    "Tutorial33.html",
    "33 诊断未初始化调用",
    "预计 10 分钟 · 准备工作 01 运行第一拍 相关参考 沿着数据读代码 在 try 块里先调用 spin_once，捕获未初始化产生的 logic_error。 随后执行 init 并连续调度。确认先输出 rejected=1，再从 1 计数到 10。 完整示例代码 初始化前只试一次 spin_once() 验证错误路径。随后调用 init() 和 spin()，由 Timer 每秒驱动一次计数。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_33_init_order ./build/examples/lesson_33_init_order 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 rejected=1 ticks=1 … ticks=9 ticks=10 动手实验 把 init 移到 try 之前，检查保护逻辑是否仍会触发。 排错提示 这个示例故意违反调用顺序。业务入口应先完成初始化，再启动工作线程。"
  ],
  [
    "Tutorial34.html",
    "34 唤醒等待线程并退出",
    "预计 10 分钟 · 准备工作 19 无载荷唤醒 相关参考 沿着数据读代码 让 Idle 停在信号等待中，由 Watchdog 的定时器发起整棵树的停止请求。 等待 spin 返回。确认没有收到业务通知的 Idle 没有执行 run。 完整示例代码 Watchdog 每 100 毫秒倒计时一次。Idle 一直等待信号，停机时被唤醒并退出，业务回调次数仍为 0。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_34_shutdown ./build/examples/lesson_34_shutdown 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 remaining_ticks=90 remaining_ticks=80 … remaining_ticks=0 idle_calls=0 动手实验 在 spin 前通知一次，确认等待线程执行后仍可退出。 排错提示 仅设置自己的退出标志不一定能解除等待。需要调用框架的 request_stop，并回收外部线程。"
  ],
  [
    "Tutorial35.html",
    "35 验证应用实例隔离",
    "预计 10 分钟 · 准备工作 31 复现覆盖和跳帧 相关参考 沿着数据读代码 派生 App 的 configure 使用 getComponent 分别设置两个实例。两个相机均每 500 毫秒唤醒，第二个相机每两拍才发送一次。 观察同名 RawFrame 在两个实例中最终分别为 20 和 10。用 CTest 复跑这一断言。 完整示例代码 两个实例并行执行 spin()，各自管理工作线程。相机都每 500 毫秒醒来，第二个实例每两拍才发一帧。 运行入口 · main.cpp 组件定义 · application.hpp 构建与验收 在仓库根目录运行。已配置同一构建目录时，可跳过第一行。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_35_isolation ./build/examples/lesson_35_isolation 默认运行约 10 秒，以下为输出节选。加 --fast 可减少运行拍数。 first=1 second=1 … second=10 first=20 second=10 动手实验 将第二个实例的 divider 改为 1，观察它提前退出后第一个实例是否继续运行。 排错提示 如果计数串扰，检查全局可变对象和静态局部变量。装配状态应由每个实例持有。"
  ],
  [
    "Tutorial36.html",
    "36 定位连续执行超时",
    "沿着数据读代码 Camera 每 500 毫秒发送一帧。Detector 由 Listen 唤醒。等待图像的时间不计入 run 的 40 毫秒预算。 --slow 模拟每帧耗时 80 毫秒的处理。第三次连续超时才提示，持续超时期间只报一次。一次按时完成就重置计数。 完整示例代码 运行入口 · main.cpp 组件与装配 · application.hpp 构建与验收 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON -DTACT_DIAGNOSTICS=DEBUG cmake --build build --target lesson_36_run_budget ./build/examples/lesson_36_run_budget --fast --slow ./build/examples/lesson_36_run_budget --fast 两次都应以 processed=4 结束。只有第一次会在标准错误流输出 TACT-W2002 。去掉 --fast 后，正常路径持续约 10 秒，完成 20 次处理。 动手实验 让 slow 只在 processed 小于 2 时生效。再次运行慢路径，前两次超时不会产生告警。 排错提示 若只有零星慢帧，检查连续次数。计时包含 run 内部阻塞，不能据此断定 CPU 已经饱和。"
  ],
  [
    "Tutorial37.html",
    "37 查找可靠交付的等待点",
    "沿着数据读代码 Controller 每 500 毫秒调用 deliver。Motor 收到 Command 后调用 take，发送线程才会继续。 --slow 只在第一条指令的 take 前等待 120 毫秒。发送端等待 40 毫秒时就能报告 Command，随后仍会等待确认。 完整示例代码 运行入口 · main.cpp 组件与装配 · application.hpp 构建与验收 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON -DTACT_DIAGNOSTICS=DEBUG cmake --build build --target lesson_37_delivery ./build/examples/lesson_37_delivery --fast --slow ./build/examples/lesson_37_delivery --fast 两次都应以 confirmed=4 结束。只有第一次会在标准错误流输出 TACT-W2005 。去掉 --fast 后，正常路径持续约 10 秒，完成 20 次处理。 动手实验 把延迟移到 take 之后。确认会提前到达，W2005 应消失。只有业务允许先确认接收时才能这样调整。 排错提示 若不停机，检查所有分支是否都能调用 take。DEBUG 中的告警不会替业务确认消息。"
  ],
  [
    "Tutorials.html",
    "分级教程",
    "从第一拍开始 → 安装和构建 系统设计手册 各课调用 init() 后进入 spin() 。 Timer 驱动周期任务， Listen 在新数据到达时唤醒下游。模块请求停机后，框架回收工作线程。第一次使用时，先在仓库根目录配置一次。各课均可单独构建。普通课程使用模拟输入，程序默认持续运行约 10 秒，期间输出状态并校验结果。加上 --fast 可减少运行拍数，触发周期保持不变。修改实验数据后，原验收条件可能返回非零，请同时核对预期。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target lesson_01_hello ./build/examples/lesson_01_hello 只安装了 C++20 和 CMake？按 精简构建说明 跳过第三方库。想按问题查找，可以从 跳帧 、 交付阻塞 或 姿态缺失 开始。 基础入门 从定时心跳开始，沿着端口追踪跨线程的数据流。 01 运行第一拍 由 Application 驱动一个 Module。 02 发布与接收 用同一载荷和 Topic 配对两个端口。 03 周期触发 让 Timer 每 100 毫秒唤醒模块，累计 100 拍后退出。 04 按输入唤醒 让接收线程等待新样本。 05 串联三级管线 沿两条 Wire 逐级校准样本。 06 导出系统结构 在运行前检查连接和 Topic。 过程与状态 从局部状态走向按时间查询的共享信息。第 12、13 课使用 YAML。 07 拆分同步过程 由 Module 同步调用 Process。 08 共享模块内状态 让过程更新模块持有的局部计数。 09 跨模块共享姿态 一个模块写入姿态，另一个模块只读访问。 10 写入初值 在 init 阶段准备共享姿态。 11 按时间戳查历史 使用采集时间查询对应姿态。 12 读取 YAML 参数 从内嵌配置取出整数增益。 13 共享分组配置 两个模块读取同一张表的不同子键。 通信与调度 分发、选择、可靠交付与设备回调。 14 显式多路输出 分别向显示和录像端发送同一帧号。 15 按掩码分发 改变掩码让两路分别接收不同帧。 16 动态选择输入 在主备输入之间切换。 17 请求与回复 通过可靠端口回传相机实际采用的曝光值。 18 接入设备回调 用定时模块模拟设备回调，每秒交付一帧。 19 无载荷唤醒 让一次通知触发一次复位。 20 自定义触发条件 把两个外部脉冲合成一个唤醒事件。 21 组合自定义插件 通过 Plugin 将启动诊断加入组件树。 22 运行期调参 用 Parameter::set 更新已有键，核对连续两拍的增益。 系统设计 用模拟设备验证真实系统中的帧同步、控制切换和降级策略。 23 采集、预览与录像 用设备回调驱动可独立关闭的录像分支。 24 同步图像与姿态 回放一帧命中和一帧缺失的姿态数据。 25 检测与连续跟踪 用局部状态记录连续命中，模拟丢失后的复位。 26 切换自瞄与能量机关 同步切换帧分发掩码与指令选择索引。 27 并行双相机 让两个设备并发发布帧号，配对后再处理。 28 装配完整自瞄回放 组合设备、初始化、同步过程、两级总线与下行指令。 排错与测试 先复现问题，再通过编译诊断或可重复的输出验证修复。 29 排查载荷类型不一致 用编译期检查定位同一 Topic 两端的类型冲突。 30 排查重复输出 为两个输出分配独立的语义 Topic。 31 复现覆盖和跳帧 比较快采集与慢读取，观察普通端口跳过的帧数。 32 处理数据尚未到达 先读空槽，随后写入并恢复。 33 诊断未初始化调用 先触发生命周期异常，再按正确顺序启动。 34 唤醒等待线程并退出 一个定时模块主动停机，另一个模块一直等待外部通知。 35 验证应用实例隔离 用相同 Topic 的两个装配实例验证独立接线和状态。 36 定位连续执行超时 用同一组帧比较正常处理和连续超时，观察告警何时触发。 37 查找可靠交付的等待点 让发送端等一次迟到的确认，观察告警与消息交付的先后顺序。"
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
