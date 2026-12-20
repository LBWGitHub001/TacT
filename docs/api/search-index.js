// 按页面章节组织离线搜索数据。
const sections = [
  [
    "README.html",
    "快速开始",
    "Topics Are Compile-time Types. RoboMaster 机载视觉用的单进程计算框架。头文件库，C++20。热路径按编译期类型访问，不按 Topic 名字查找。命名空间 tact 。Topic 规范写法是 tact::Topic<\"Name\"> ：字符串字面量做成编译期类型，同一条线两端写同一个名字。 公理与定义见 docs/Axioms.md 。装配单位都是组件： Application → Module | Device | Router | Initial ； Process 只挂 Module，与 Module 不平级。 数据走三条路： 路 用户写的类型 用途 直连 InPort / OutPort Module 之间 1-1 传当前帧。同一 Topic 恰好一对，无记忆 跨 Module 存储 GlobalBus<Type, Topic> * 坐标系、底盘等。带时间戳， at(t) 精确匹配 模块内存储 LocalBus<Type, Topic> * 状态机等。只保留当前值 从 最小应用 开始，先跑通一帧，再按需选择 数据通信 、 触发机制 和 线程管理 。本地直接打开 docs/api/index.html 可离线浏览和搜索全部文档。 设计约束见 docs/Axioms.md 、 docs/Layers.md 、 docs/Architecture.md 、 docs/Dataflow.md 、 docs/Trigger.md 、 docs/Encapsulation.md 、 docs/Thread.md 。使用 TacT 的业务工程按 docs/ProjectLayers.md 分成 Methods / Modules / Application。 "
  ],
  [
    "README.html#s0",
    "快速开始 / 依赖",
    "依赖 CMake 3.16 或更高 C++20 编译器 线程库 配置时能访问 GitHub（FetchContent 拉取 GoogleTest 1.14.0，只给测试用） 可选：yaml-cpp（ TACT_WITH_YAML ，系统没有则 FetchContent 0.8.0） "
  ],
  [
    "README.html#s1",
    "快速开始 / 构建与测试",
    "构建与测试 本仓库是独立 CMake 工程 tact ，不是给别的工程 add_subdirectory 的子模块。 cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug cmake --build build ctest --test-dir build --output-on-failure ./build/examples/min_app/min_app xdg-open build/struct/min_app.png 示例打印 frame=0 recorded=0 detections=2 ，并以 0 退出。编译示例时把结构图写到 build/struct/ （Port 实线，Bus 虚线；本机有 Graphviz 则同时写出 PNG 和 PDF，否则只写 DOT）。CMake configure 不导出图片。关掉： -DTACT_VIEW_STRUCT=OFF 。 可选开关： 选项 默认 作用 TACT_BUILD_EXAMPLES ON 最小应用 min_app TACT_BUILD_TESTS ON GoogleTest 与契约编译失败用例 TACT_VIEW_STRUCT ON 编译时写出 build/struct/*.png 与 *.pdf TACT_WITH_YAML ON 预设 Parameter ，需要 yaml-cpp（ tact::yaml ） TACT_SANITIZER 空 GCC / Clang 可选 address （ASan）或 thread （TSan） 用独立构建目录运行并发压力测试。启用消毒器后，CTest 按测试程序分组，普通构建仍逐用例登记。 for san in address thread; do cmake -S . -B \"build-$san\" -DTACT_SANITIZER=\"$san\" -DTACT_VIEW_STRUCT=OFF cmake --build \"build-$san\" --target concurrency_test -j4 ctest --test-dir \"build-$san\" -R '^concurrency_test$' --output-on-failure done 契约用例在 ctest 里跑，不在配置阶段 try_compile 。CLion 打开本目录即可。 "
  ],
  [
    "README.html#s2",
    "快速开始 / 目录",
    "目录 tact/tact.hpp 用户总头：一次收齐组件、存储、触发器、端口 tact/core/ 概念：IPort、Bus、Plugin、类型检查 tact/component/ Application / Module / Process、Initial、Parameter、Server、DataFanout / DataSelector、Device tact/port/ InPort / OutPort、RequestPort / ResponsePort tact/memory/ GlobalMemory / LocalMemory tact/trigger/ Timer、InputTrigger、TaskLoop examples/<app>/main.cpp 入口 examples/<app>/application.hpp 装配根，只组合 module/ examples/<app>/module/ Module / Process / Device 与载荷类型 examples/min_app/ 相机 → 检测 / 录制 → 瞄准 examples/port_line/ 计时源 → 低通 → 卷积打印（纯 Port） examples/fanout_app/ Tracker 同一份目标扇出：规划 / 目标信息 / debug 三路 examples/continue_app/ Detector 内 Solver / Aimer 两个 Process，同线程 detect → solve → aim examples/param_app/ Parameter 把 YAML 装进一张表，调用端只拿 ReadOnly examples/router_app/ DataFanout / DataSelector，控制线运行期切 mask / index examples/device_app/ Device 自持线程相机 → InputTrigger Sink tests/unit/ 端口、存储、插件、触发、spin tests/integration/ 最小应用，含线程版 TaskLoop tests/compile_fail/ 违反契约时必须编译失败 docs/ 设计约束；工程分层见 docs/ProjectLayers.md tact/tools/ struct_for_view → Graphviz "
  ],
  [
    "README.html#s3",
    "快速开始 / 最小应用",
    "最小应用 examples/min_app 把一条管线装进 Application 。用户 Module 钉死 Parent 为该 App，声明在 .hpp 、 run / 构造在 .cpp ： CameraModule ：自触发，同一帧分别 send 到 Topic<\"RawImage\"> 和 Topic<\"RecordImage\"> DetectorModule ：输入触发。 GlobalBus 取云台角， LocalBus 推进状态机，算法不绑存储 RecorderModule ：输入触发，收录制路 AimModule ：输入触发，收检测结果 同一 Port Topic 必须恰好一个 OutPort 和一个 InPort 。派生 App 里写 static_assert(check_application<模块...>()) ，否则编译失败。运行时端口登记到 该 Application 的 PortBank，两个 App 实例互不抢 Topic。两路下游是两个 Topic、两次 send 。 main 里先 app.init() ，再 app.spin_once() 按构造顺序跑 camera → detector / recorder → aim，不必手写四个 run() 。 examples/port_line 是无 Memory 的纯 Port 链： Timer 源发正弦样点 → 低通 → 卷积核 FIR，打印到屏幕。mixin 调用必须写 this->Trigger::period() / this->Port::send 。 main 里 app.spin() ，超时后 request_stop() 。 examples/fanout_app 以 auto_aim_/src/sentry_debug.cpp 为原型，演示一对多： TrackerModule 声明三个 OutPort （ TrackedTarget / TelemetryTarget / DebugTarget ， Type 同为 TargetFrame ）， run() 里显式 send 三次。三路消费者触发方式不同： PlannerModule 是 Timer 周期轮询最新目标， InfoPublisherModule 与 DebugPlotModule 是输入触发，后者可配置每帧耗时。槽只留最新一份，慢分支来不及处理的帧被覆盖，不会拖累主链。 examples/router_app 用现成 DataFanout / DataSelector （ layer::Router ，不占线程）：控制 Module 每拍 send mask / index， spin_once 里切出口和入口。合并 / 分发是 Router 内部 get 再 send ，不是一条 Wire 接到多个 In。 examples/device_app 用 Device ：相机自持 std::thread 里 send ，框架不给它开线程。下游 Sink 是 InputTrigger Module， app.spin() 只拉起 Sink。 request_stop 时 Device 自己 join 内部线程。 "
  ],
  [
    "README.html#s4",
    "快速开始 / 参数配置",
    "参数配置 开启 YAML 支持后，把参数组件放在消费者之前。参数表按点号分隔的键组织。需要运行时调参的模块应在每拍开始时读取快照。详见 参数与在线更新 。 examples/param_app 是 Parameter → Source → Filter → Sink 。 Source 读幅值、频率、偏置， Filter 读 ekf.r_yaw ， Sink 读半径、编号和 retry 。默认构造走内嵌 YAML； ./param_app examples/param_app/configs/standard.yaml 从文件载入。 examples/continue_app 演示 Process 只挂 Module： Camera → Detector → Uart 。 SolverProcess 与 AimerProcess 是 DetectorModule 的成员，没有 Port、没有 Trigger、没有框架线程。 detector.run() 里 detect → solver → aimer 再 send ，中间数据是函数参数，本帧指令在检测线程回到 wait 前就已写入串口槽。 Solver 还用帧时间戳从 GlobalBus 里取同一时刻的云台姿态。 app.spin() 只给三个 Module 开线程。 "
  ],
  [
    "README.html#s5",
    "快速开始 / OmniScope 在线调参",
    "OmniScope 在线调参 Parameter 从 YAML 发布参数表，运行期消费 OmniScope 的 JSON 改值并写回同一条总线。业务模块在每拍读取一次参数快照。在线更新在内存中生效，进程重启后重新读取 YAML。 git clone --depth 1 git@github.com:nuaa-rm/OmniScope.git third_party/OmniScope cmake -S . -B build -DTACT_WITH_OMNISCOPE=ON -DTACT_VIEW_STRUCT=OFF cmake --build build --target omniscope_params -j4 ctest --test-dir build -R 'omniscope_params_e2e' --output-on-failure third_party/OmniScope/ 是本地独立仓库，TacT 会忽略这个目录。构建需要 OmniScope C++ SDK 的依赖及 Python 3（启用测试时）。业务程序链接 tact::omniscope ，可参考示例的装配顺序。 "
  ],
  [
    "README.html#s6",
    "快速开始 / 用 Watch 验证热调参",
    "用 Watch 验证热调参 在 TacT 根目录构建上述示例后，打开两个终端。先在第一个终端启动示例，并保持其标准输入打开。 printf 'gain: 1\\n' > build/omniscope-demo.yaml ./build/omniscope_params build/omniscope-demo.yaml 15000 在第二个终端启动包含热调参面板的 OmniScope 本地副本。若改过前端源码，先运行 ./host/ui/build.sh 。 cd third_party/OmniScope ./host/start.sh 在门户里打开 tact-param-demo 的 Watch，按键名 gain 提交新值。在线设备需要由此 Host 注册为队首。第一个终端打印 applied=... 时表示业务模块已读到该值。验证完成后，在第一个终端按回车即可结束示例。 远端 OmniScope 克隆命令只提供 SDK 和 Host 原始源码。Watch 热调参面板位于本次修改的本地 OmniScope 副本，重新克隆时需另行保留这些改动。CLI 联调测试只依赖原始 SDK 和 Host 控制通道。 "
  ],
  [
    "Guideline.html",
    "系统设计手册",
    "Guideline 拿到一个新需求时，先选一个可以观察的输出，沿着它反推输入、状态和等待条件。本文用 continue_app 走一遍这个过程。设计结束时，你应该能交给队友一张数据流图、一份通信约定和一组可复现的验收场景。 已有系统要加功能时，可以直接看第 5 节的扩展示例。准备评审时，复制最后一节的模板。 "
  ],
  [
    "Guideline.html#s0",
    "系统设计手册 / 1. 从输出定义一拍",
    "1. 从输出定义一拍 先写一句能用日志验证的话。以相机到串口为例，每处理一张新图像，就生成一条带原始帧号的结果；即使没有检测到目标，也要让接收方知道本帧无效。 “处理过的帧”和“相机产生的帧”要分开统计。  设计问题 案例中的选择 对实现的影响 哪个事件开始一拍？ 检测端获得新的图像帧号 同一帧不重复解算 哪些数据必须对应同一时刻？ 图像与拍摄时刻的姿态 传递采集时间，按同一时间基准查询 消费者落后时保留什么？ 保留最新图像 允许帧号跳跃，记录跳帧数 哪个事件算完成？ 串口接收模块记录了结果 可验证软件链路，不能据此断言硬件已执行 多久以后结果失效？ 由业务给出最大允许帧龄 在输出端复核帧龄，另外规定断流时的超时行为  给延迟留出可测量的预算。 假设某项目要求从采集到记录的 P95 帧龄不超过 20 ms，可以先分配采集与交接 3 ms、检测 10 ms、解算与规划 3 ms、输出 2 ms，剩余 2 ms 吸收抖动。这些数字仅作演算。验收时按帧号配对采集与输出时间，计算每帧差值，再取整体 P95。各阶段的 P95 相加不能代替端到端测量。另报跳帧率，避免遗漏被丢弃的慢帧。 "
  ],
  [
    "Guideline.html#s1",
    "系统设计手册 / 2. 先画一条能运行的链",
    "2. 先画一条能运行的链 下面是示例的逻辑视图。横向箭头是独立的 Port 连接，竖线表示访问同一份全局存储。方括号内的两个过程由 Detector 同步调用。  G1 · GimbalPose（按帧号查询） 写入 │ │ 读取 │ │ Camera ── RawImage ──▶ Detector [Solver → Aimer] ── AimCommand ──▶ UartSink 定时采集 图像到达后执行 结果到达后执行  跟随第 42 帧走一遍，检查每一步由谁推进。  Camera 先以 42 为键写入姿态，再发送第 42 帧。颠倒顺序会让下游有机会先读到图像。 Detector 跳过空输入和重复帧，把观测及帧号传给 Solver。即使观测无效，仍会生成本帧结果。 Solver 用 42 查询姿态。Aimer 生成结果并保留帧号。两步之间通过函数参数传值。 UartSink 读取最新结果。若它落后，记录中可能直接从 41 跳到 43。需要逐条确认的业务应重新选择交付方式。  示例把帧号当成时间键，便于构造精确匹配。真实相机和姿态传感器若各有时钟，需要先确定时钟换算、时间单位和容许误差。默认的精确查询不会自动寻找最近样本。 "
  ],
  [
    "Guideline.html#s2",
    "系统设计手册 / 3. 按等待条件划分组件",
    "3. 按等待条件划分组件 把“谁需要独立等待”写在每个方框旁。示例中有三个等待点，所以连续运行时有三条框架线程。Solver 和 Aimer 只消费同一次计算的上一步结果，拆成独立模块会增加两次交接，还要决定中间结果能否被覆盖。  遇到的需求 从哪种设计开始 何时重新考虑 固定节拍取样 Module 配 Timer SDK 已经持有回调线程时改用 Device 新帧到达后处理 Module 配 InputTrigger 多个输入时指定唯一驱动源，其他输入明确时间对齐规则 同一帧内继续计算 普通函数，或由 Module 同步调用的 Process 需要独立频率、阻塞等待或隔离慢消费者时再拆 Module 等待外部重置 Module 配 SignalTrigger 通知不带数据，需要传值时单独设计数据通道 只在启动时提供共享初值 Initial 运行时还要改值时，指定持续负责写入的组件 按已有控制量分发或选择 Router 决策依赖共享状态时，交给 Module 计算控制量  Application 负责组合、初始化和停止组件。数值算法留在 Methods 层，用业务类型定义输入输出。Module 负责连接框架与算法。具体目录建议见 业务工程分层，各组件能力见 组件选型。 "
  ],
  [
    "Guideline.html#s3",
    "系统设计手册 / 4. 给每条连接写清约定",
    "4. 给每条连接写清约定 先填表，再声明端口。表里写不清的地方，通常就是联调时会遇到的歧义。  名称与载荷 写入方 → 读取方 触发与保留方式 缺失或积压时 RawImage · Frame Camera → Detector 图像驱动，普通 Port 保留最新帧 空输入跳过，重复帧不重算 GimbalPose · Pose Camera → Solver GlobalBus，按帧号查历史，不唤醒计算 记录未命中，按项目规定决定是否输出有效结果 AimCommand · Command Detector → UartSink 结果驱动，普通 Port 保留最新值 可跳过旧结果，接收端检查来源帧号  选择通信方式时，先问数据要保留多久。 同一调用链用函数参数。模块内多个过程共享当前状态时用 LocalBus。跨模块按时间回查时用 GlobalBus。需要唤醒下游处理新数据时用 Port。可靠交付会让发送方等待对端取走数据，双方必须能独立推进。确认取走也不能证明业务执行成功。 估算历史容量。 若姿态每 2 ms 写一份，最晚在采集后 12 ms 查询，期间最多又写入 6 份。包含原样本至少需要 7 个槽。再按实际突发量和调度抖动增加余量。扩容只能缓解淘汰，无法修复时钟不同步或样本尚未到达。 明确有效期。 跨线程保存图像或跨多次读取复用样本时保留共享句柄。不要长期缓存一次读取返回的裸指针。每份可变状态应写明谁负责更新，多个写入方还须约定更新顺序。详见 端口 和 存储。 "
  ],
  [
    "Guideline.html#topic-naming",
    "系统设计手册 / Topic 命名规范",
    "Topic 命名规范 用名字说明传递的内容，把连接关系留给拓扑图。 评审时遮住两端组件名，只看 Topic，读者应能判断这份数据是什么。若只是替换算法、调整线程或重命名组件，数据约定不变就保留原名。  采用 PascalCase，用英文单词和必要的数字。按“业务域 + 数据含义 + 可选限定词”组织，省略没有区分作用的部分。使用 GimbalPose、AimCommand，避免下划线、空格和生僻缩写。 禁止用 AToB 拼接上下游名称。避免把厂商、接口、类名写入 Topic。不要用 Data、Info 或 Msg 代替具体含义，也不要给业务名称追加 Topic、Port、Bus。 同一份载荷有多个出口时，按用途区分。相机图像可分成 AimImage、BuffImage、RecordImage 和 PreviewImage。每路仍有独立的 Topic。若用途相同，优先使用稳定的空间标识，如 FrontImage、RearImage。只有设备编号稳定且确有意义时才使用 Omni0Image、Omni1Image。 Bus 按共享量或状态命名。时间键、更新频率和过期策略写进通信约定。框架已有的固定标识直接复用，例如参数表使用 tact::ParamTopic，避免单独修改消费端。   数据类别 示例 名称要回答的问题 图像与观测 RawImage、ArmorObservations、BuffObservations 是原始输入，还是某类观测结果？ 跟踪结果分支 TrackedTarget、TelemetryTarget、DebugTarget 同一目标用于规划、遥测还是调试？ 控制量 ImageRouteMask、CommandSelection 是分发掩码，还是选路索引？ 请求与响应 DoubleRequest、DoubleResponse 请求执行什么操作，哪条是回复？ 共享与局部状态 GimbalPose、ChassisState、AimTrackerState 读取的是哪一份状态？  命名风格由评审把关。编译期 Topic 区分大小写，改名会改变类型。迁移时同步更新发送端、接收端、输入触发器、路由模板和测试。对同一应用中的每个 Port Topic，使用接线检查确认恰好一入一出、载荷类型一致、交付方式匹配。Bus 可以有多个访问者。 "
  ],
  [
    "Guideline.html#s5",
    "系统设计手册 / 5. 面对新需求，改哪一层",
    "5. 面对新需求，改哪一层 "
  ],
  [
    "Guideline.html#s6",
    "系统设计手册 / 增加一个耗时的录像分支",
    "增加一个耗时的录像分支 给相机增加独立输出，使用新的 Topic 连接 Recorder。两路可以共享同一帧的只读句柄，每条 Wire 仍然只有一对端点。让 Recorder 独立等待，主动把录像处理放慢，再比较检测链的 P95 帧龄和录像跳帧数。参考 fanout_app。 如果录像必须逐帧完整，普通覆盖端口不能满足要求。先测持续写盘吞吐量并决定过载时允许阻塞谁。直接在采集线程等待录像确认，会把写盘延迟传给检测分支。 "
  ],
  [
    "Guideline.html#s7",
    "系统设计手册 / 增加模式切换与多路合并",
    "增加模式切换与多路合并 参考 full_app，由 CameraSwitch 读取模式并发布控制量，DataFanout 负责分发，DataSelector 负责选择输出。Router 没有独立线程，设计图中需要写出谁调用它。 切换时要特别检查旧结果。若业务不允许上一模式的结果进入新模式，可在输入和结果中携带模式代号及切换序号，输出前核对。用“切换后旧分支才返回”验证这条规则。 "
  ],
  [
    "Guideline.html#s8",
    "系统设计手册 / 替换为带回调的设备",
    "替换为带回调的设备 将 SDK 循环归给 Device。回调只发布本设备的数据，下游 Module 等待输入。启动期间要避免消费者尚未就绪时收到不可丢失的数据。停机时先阻止新回调，再解除阻塞、等待已有回调返回，最后释放它们仍可能访问的对象。参考 device_app。 "
  ],
  [
    "Guideline.html#s9",
    "系统设计手册 / 6. 先验证正确性，再测并发",
    "6. 先验证正确性，再测并发 在仓库根目录运行以下命令。依赖和可选构建项见 快速开始。 cmake -S . -B build -DTACT_BUILD_EXAMPLES=ON cmake --build build --target continue_app ./build/examples/continue_app/continue_app  查看末尾的统计。先确认 sent > 0 和 detector/solver/aimer same thread: yes。再比较 detector、solver、aimer 的计数。示例运行时间有限，采集数和接收数不要求固定相等。仅有线程一致和非零输出，还不能证明时间对齐或超时策略正确。  验收场景 怎么制造 应观察什么 正常与无目标帧交替 回放已知帧号和有效标志 输出能追溯到输入，无效帧不沿用上一帧有效标志 姿态缺失 跳过一条指定时间键的写入 未命中计数增加，业务执行约定的降级动作 下游过慢 人为延长一个消费者的处理时间 覆盖链出现可解释的跳帧，关键链延迟仍在预算内 输入中断 停止图像发布，保持应用运行 独立的超时检测能发现断流，旧结果按约定失效 等待中停机 在没有新输入时请求停止 等待者退出，设备和框架线程均已回收，无销毁后访问  示例与部署的差距。 当前 Solver 在姿态缺失时记录未命中并保留默认姿态，Aimer 根据观测有效性设置控制标志。若项目要求姿态缺失时禁用输出，就必须额外检查姿态命中状态。断流时输入触发模块可能不再运行，超时检测应由仍能运行的接收端或独立周期任务承担。上表是建议的验收计划。 "
  ],
  [
    "Guideline.html#s10",
    "系统设计手册 / 7. 可复制的设计评审模板",
    "7. 可复制的设计评审模板 每个新功能填一份。若仍有未确定的阈值，写清测量方法、负责人和决定时间。  项目 待填写内容 一拍的定义 起点事件、完成事件、输入与输出的关联标识 时延与吞吐 目标频率、最大帧龄、P95 预算、允许跳帧率、测量窗口 组件与线程 每个组件的职责、等待条件、调用者、线程归属 通信约定 Topic 的业务含义、载荷、生产者、消费者、覆盖或确认策略 状态与时间 写入责任、时钟基准、单位、历史容量、样本未命中策略 生命周期 初始化依赖、首帧就绪条件、停机唤醒、回收顺序 故障与验收 故障注入方法、预期结果、日志字段、通过阈值  评审时让一位没有参与实现的同学沿图追踪一帧，再让他解释“下一帧永远不来时，谁会发现并处理”。两个问题都能从设计中得到明确答案，再进入实现。画图约定见 StructView 绘图规范。 "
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
    "计算分层 从外到内。App 层组件带全局 Memory 与 enable_wire ，再 组合 下一层 Module 组件。每个 Module / Process 构造时收 Parent & 。Module 经 mixin 带 Trigger 与端口； run 是入口，无 Port 参数。相同 Port Topic 的 In/Out 由 check_application 在编译期校验 1-1，Module 构造时登记到本 Application 的 PortBank 配成 Wire。Process 没有 Port ，经 parent() 追溯 Bus。见 Encapsulation.md 。  层 职责 Application Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application, Global>, enable_wire> 。组合各 Module / Device / Router / Initial，构造时全部收 *this 。Port 登记到本实例 PortBank，不手写 connect() 。 init() 串行走整树。 spin_once / spin / struct_info 在 IPlugin 上。派生 App 里写 static_assert(check_application<带 PortsTuple 的组件...>()) 。见 Encapsulation.md 。 Module Module<Parent, Trig, Ports...> 。入口是无参 run 。一律混 enable_thread 。mixin 调用必须写 this->Port::get<Topic>() / this->Port::send<Topic>() / this->Trigger::period() ；Bus 绑定用 CREATE_GLOBAL_BUS(slot) 。见 Encapsulation.md 。 Trigger Module 框架线程的停车位。 enable_trigger<Derived, Trig> 只存在于 Module。契约：自触发、输入、信号触发；预设 InputTrigger<Topic> 听该 InPort。见 Trigger.md 、 Axioms.md 。 enable_thread 声明框架线程。只有 Module 可混入。 Application::spin() 只给带此能力的直接子组件开线程并 join。见 Thread.md 。 Device Device<Parent, Ports...> 。Port（可空）+ Local Memory + 两种 Bus。无 Trigger，无 enable_thread 。设备循环在用户代码里起，由用户在 request_stop 里停并 join。见 Axioms.md 、 Layers.md 。 Initial Initial<Parent> 。无 Port、无 Trigger、无线程。只在 init() 跑一次。 init_memory 创建带初值的 GlobalMemory。 Task 即 run 及其内部 Process。状态机 idle / busy / shutdown 在 Trigger。框架线程只看 enable_thread 。输入 / 信号用 TaskLoop 。不是独立抽象类。 Process Process<Parent> 。Module 里的一段过程。无 Port、无 Trigger、无 enable_thread 。 parent() 追溯。由父 run() 同步调用。 不允许为了给某个算法喂数据，去改整条函数调用链。沿管线的数据从 Port 进来；坐标系经 Module 上的 GlobalBus 取，再作为值传给 Process；状态机由 Process 从 LocalBus 取。 "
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
    "以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 组件与装配。  "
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
    "继续阅读  最小应用源码 端口与可靠交付 数据流机制  "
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
    "1. 应用分层与横向总线 默认横向视图从上到下分为四行。只显示应用中实际存在的组件，空的初始化行或总线行自动省略。 App 显示应用名，外框包围整个应用。 Initial 与 Parameter 并排显示，标明各自访问的共享量。已写入的槽位标注 WRITE，橙色实线箭头指向对应的 GlobalBus 格子。Parameter 在运行期仍可更新参数。 GlobalBus 按 | A | B | C | D | 分格横排。每格显示图内编号、Topic 和载荷类型。 Plugin 与数据流 沿 Port 从左到右排布。模块的接口使用白底，LocalBus 在所属模块内部横排。绿色编号对应上方的全局总线。Process 的全局访问合并到所属 Module，保留原始 JSON 中的访问者信息。  上图是说明四行布局的组合示意，取材于 param_app 和 full_app。下表展示 full_app 的主链与分支。 表中列号表示横向位置，列名概括主链的处理阶段。两路全向检测在第 2 列即可开始。每条分支使用独立的 Router 端口。 泳道 1 采集 2 切换 3 分发 4 检测或消费 5 跟踪 6 选择 7 输出 自瞄 hik camera_switch image_route aim_detector aim_tracker cmd_route uart 能量机关 同上 buff_detector buff_tracker 同上 客户端 同上 client 全向 0 usb0 omni_det0 全向 1 usb1 omni_det1 “同上”共用一个 Router。分发端按目的泳道从上到下排出口，选择端按来源顺序排入口。PreviewImage 在 client 终止，不能续接选择器。 ImageRouteMask 从 camera_switch 到 image_route，与 RoutableImage 平行分轨。CommandSelection 从 camera_switch 沿主链上方直达 cmd_route。不得穿过检测框。 referee_seed 在初始化区引用 RefereeState。uart 即使访问同一存储也留在最右列。全向检测与跟踪通过对应的 G 编号关联。 "
  ],
  [
    "StructView.html#s1",
    "StructView 绘图设计规范 / 2. Plugin 层级与专用角色",
    "2. Plugin 层级与专用角色 Parameter 直接显示角色名。Server 同时显示角色和业务类名，例如 Server · EchoServer。分发与选择分别显示 DataFanout 和 DataSelector。模块内部的同步过程统一显示为 Process，并保留具体类型名。图底部只列出当前图使用的组件样式，最外层 Application 单独标注。  可编辑的多页 draw.io 文件 每个组件均提供同名 SVG 和 DOT 文件。九张组件图均取自示例应用，04 为 DataSelector。独立图省略父子组件和跨组件接线。 类型 强调色 浅底 识别方式 Application #193956 #F1F5FA 最外层容器，包含各组件与共享存储 Module #265EAD #E4EEFF 普通计算模块，蓝色圆角容器 Parameter #8B460B #FFE7C7 参数模块，橙色容器与标签页形接口 Server #A52648 #FFE7EF 请求应答模块，玫红色容器与组件形接口 DataFanout #6444A1 #F2ECFF 分发路由器，标题标明 DataFanout DataSelector #4338A1 #E1E7FF 选择路由器，靛色切角框 Device #086959 #DCF5EE 设备，绿色卡片 Initial #875514 #FFF3D6 初始化组件，浅黄色卡片 Process #3667A4 #FFFFFF 模块内部的同步过程 每个 Plugin ID 只出现一次。无子节点的 Module 保留标题和端口，无连接的 Plugin 放在所属容器的独立区。能力按实际导出值用灰色文字列出。Highest、Wire、Trigger 不画成 Plugin。LocalBus 只显示实际创建的槽位，隐藏通用的局部存储和访问能力标签。 "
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
    "5. 出图验收 样例 检查方法 full_app 对照装配树逐个核对六类 Plugin；沿自瞄和能量机关两路均能追到 uart；两条控制线可独立追踪；两个 USB 实例不合并。 fanout_app 逐条数 Tracker 的三路输出，确认三条独立 Wire；ImageHistory 与 TrackerState 的线型、作用域不同。 min_app DetectionState 保留在检测模块内，GimbalPose 位于全局区；Process 没有虚构 Port。 同名存储与共享客户端 同 Topic 的 Pose 和 Velocity 各接对应存储；两个串联 Module 访问同一存储后仍左右排列。 导出与灰度 对照输入逐项核对 Plugin ID、Port 边和存储客户端集合。100% 下无线穿字、无标签裁切；去色后仍能靠标题、轮廓、线型和端点识别关系。 组件归属见 层级说明，通信约束见 数据流机制。 "
  ],
  [
    "components.html",
    "组件与装配",
    "默认能力包： 层级 默认 mixin App enable_memory<Global> + enable_bus<Application, Global> + enable_wire Module enable_port + enable_trigger + enable_thread + enable_memory<Local> + 两种 enable_bus Process 两种 enable_bus （无 Port、无 Trigger、无 Memory 能力，沿 parent() 追溯） Initial enable_bus<Global> （无 Port、无 Trigger、无线程；仅它有 init_memory ） Router enable_port （DataFanout / DataSelector；无 Trigger、无线程） Device enable_port （Ports 可空）+ enable_memory<Local> + 两种 enable_bus （无 Trigger、无 enable_thread ） CreateGlobalBus 是 enable_bus<Derived, Global> 的成员，落到带 enable_memory<Global> 的组件上创建槽。 CreateLocalBus 是 Local 成员。只有 Global 能力的 App 没有 CreateLocalBus 。有 enable_bus 不等于本节点有 Bank：Module / Device 的 GlobalBus 追溯到 App；Process 的 LocalBus 追溯到父 Module。 "
  ],
  [
    "components.html#s0",
    "组件与装配 / Application",
    "Application 进程里的装配根。类型上是带全局 Memory、GlobalBus 与接线表的组件，成员是下一层 Module / Device / Router / Initial。不继承 Module。 template <typename... Extra> class Application : public Plugin<Highest, layer::Application, enable_memory<Global>, enable_bus<Application<Extra...>, Global>, enable_wire, Extra...> {}; 职责： 打开 enable_memory<Global> ：第一次 CreateGlobalBus 时 Bank 懒创建槽（坐标系、底盘状态等，一份量一个实例） 打开 enable_wire （ tact/port/ ）：本实例一份 PortBank，带 Port 的子组件构造时把端口登记进来 Server 是现成 Module： RequestPort + ResponsePort ，用户只写 serve 。 Parameter 是现成 Module：启动时把 YAML 装进一张 ParamTable ，运行期按键改值 DataFanout / DataSelector 是 Router 组件：端口分发 / 合并，不占线程 Device 有 Port、Bus、Memory，无 Trigger；框架不 spin 、不 join 各 Module / Initial / Router / Device 构造都收 *this 不 手写 connect() ：PortBank 按 Topic 把唯一 Out 与唯一 In 配成 Wire。派生 App 里 static_assert(check_application<带 PortsTuple 的组件...>()) 一拍跑整棵树： app.spin_once() （按成员构造顺序调各子组件的 spin_once / run ）。Process 仍由用户在父 run() 内部调用 struct Application : tact::Application<> { CameraModule camera; DetectorModule detector; RecorderModule recorder; Application(); }; static_assert( tact::check_application<CameraModule, DetectorModule, RecorderModule>(), \"端口必须 1-1\"); Port 的 Wire 不走构造参数，也不走进程级表。用户不写 GlobalMemory gimbal{16} ，不写 PortBank 。 "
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
    "get、handle、send 与确认机制 bind / attach / wait_until / stop_wait 是接线与门铃实现，不是用户 API。用户等输入用 Module 继承来的 wait()。  方法 在谁身上 做什么 get() InPort 读当前句柄，空则尚未到达；不 ack handle() InPort 当前槽的 DataHandle；转发请 send(handle)，不要 send(*get()) send(T&&) / send(DataHandle) OutPort 覆盖写入、generation++、叫醒等待的 In；不拷 T send(const T&) OutPort 拷 T 进槽，并打 deprecated warning take() RequestPort 读当前句柄并确认交付 deliver(T&&) / deliver(DataHandle) ResponsePort 写入后堵住，直到对端 take；不拷 T get<Topic>() / send<Topic>() / handle<Topic>() enable_port 流水线 take<Topic>() / deliver<Topic>() enable_port 可靠交付 input_generation() 带 DriveTopic 的 Module DriveTopic 对应入端的代数 wait() InputTrigger<Topic> 模块 听该 Topic 入端门铃  同一 Topic 必须恰好一对，且两端同种：OutPort 配 InPort，或 ResponsePort 配 RequestPort。T 相同。派生 App 里 static_assert(check_application<带 PortsTuple 的组件...>())。一对多 / 多对一不允许。两个 Application 实例各有一份 PortBank，Topic 互不抢。 用户 无 connect()。Module 构造后把端口登记到本 Application 的 PortBank；两端齐了就把 In 接到唯一 Out 的槽（Wire）。不是进程级扫描。 run 无 Port 参数。get<Topic>() / send<Topic>(value) 来自 enable_port。多个 Out 各写各的 Topic。漏写某一端就是漏线，不隐式扇出。 拷贝不要和「无损失」混为一谈：  对象 规则 类内成员（Port 两端持有的句柄、可复用缓冲） 零拷贝，只移交或共享所有权 临时量（栈上局部对象、当帧算完即丢的中间值） 只应 std::move 进 send(T&&)；move 进槽一次后只交 DataHandle 转发 / 一对多 send(handle)；DataFanout / DataSelector 共享同一句柄，不拷 T 左值 send(x) / send(*ptr) 仍能编译，但会拷 T，并强制 deprecated warning  无损失指的是 Wire：没有记忆、没有查时间、没有换成另一份数据。热路径 send(std::move(x)) 或 send(handle) 不拷 T。 "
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
    "接线（Wire） 用户不写 connect()，也不声明 Wire。Application 持有全部带 Port 的子组件，并打开 enable_wire（本实例一份 PortBank）。check_application<带 PortsTuple 的组件...>() 编译期从类型列表收齐端口、校验 Topic 1-1 且 Type 相同；须在派生 App 里 static_assert。C++20 不能反射成员，无法把组件列表塞进 Application<> 模板参数。 运行时：Module / Router / Device 构造在 parent_ 就绪后把 In/Out 登记到该 Application 的 PortBank。两端齐了就接上。根在 Application，不是进程级静态表。Port 不走构造参数。裸 InPort/OutPort（不经 Module / Router / Device）不接线。 一对多 / 多对一不能在 Wire 层做（破坏 1-1）。现成 Router：DataFanout 对所有（或 mask 选中的）Out send 同一句柄（共享一份 T）；DataSelector 按控制口 index 取一路 handle 再 send 到 Out。控制线小结构体仍走 send(T&&)。控制线也是普通 1-1 Port。Router 不占线程，见 Thread.md。 "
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
    "Router 端口合并 / 分发。有 Port，无 Trigger、无 Bus、无框架线程。  现成实现：DataFanout、DataSelector。 A5：一对多 / 多对一在 Router 内部 get 再 send，不把一条 Wire 接到多个 In。 spin_once() = run()。app.spin() 仍跳过它（无 enable_thread）。 持续跑必须由某条已经存在的执行流同步调用（通常是某个 Module 的 run()）。  选它：运行期切 mask / index 的分发与合并。需要读 Bus 再决定出口的，用 Module，不要硬塞成 Router。 "
  ],
  [
    "router.html#s1",
    "路由与分支 / DataFanout",
    "DataFanout DataFanout<Parent, Type, InTopic, CtrlTopic, OutTopics...> 从一个输入获取共享句柄。FanoutControl::mask 的第 i 位对应输出列表中从零开始的第 i 路。每路使用独立 Topic。没有控制值时选中全部输出；没有输入数据时直接返回。 "
  ],
  [
    "router.html#s2",
    "路由与分支 / DataSelector",
    "DataSelector DataSelector<Parent, Type, OutTopic, CtrlTopic, InTopics...> 使用 SelectorControl::index 选择输入。没有控制值时选第 0 路。索引越界或所选输入没有数据时，本拍不发送。 "
  ],
  [
    "router.html#s3",
    "路由与分支 / 示例 · full_app",
    "示例 · full_app using ImageRoute = tact::DataFanout< Application, ImageFrame, tact::Topic<\"RoutableImage\">, tact::Topic<\"ImageRouteMask\">, tact::Topic<\"AimImage\">, tact::Topic<\"BuffImage\">, tact::Topic<\"PreviewImage\">>;  写入控制值和图像后，在当前执行流调用路由器。控制端口本身不会为路由器创建执行线程。 "
  ],
  [
    "router.html#s4",
    "路由与分支 / 源码位置",
    "源码位置 tact/component/router.hpptact/component/data_fanout.hpptact/component/data_selector.hpp "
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
    "Parameter tact::Parameter<App> 是唯一的参数 Module：启动时读 YAML，展平成 ParamTable，写入唯一一条 GlobalBus<ParamTable, Topic<\"ParamTopic\">>。其他 Module 只拿只读句柄，按点号键取引用。YAML 增删键不必改 Topic 或结构体声明。YAML 用 CMake 目标 tact::yaml（TACT_WITH_YAML=ON，默认开）。框架本体不依赖 yaml-cpp，关掉后没有 Parameter 和 param_app。 "
  ],
  [
    "parameters.html#s1",
    "参数与在线更新 / ParamTable 与 ParameterValue",
    "ParamTable 与 ParameterValue 每拍读取一次当前参数表。使用 get 返回的引用时保留对应快照的有效期。在线更新后，需要重新读取总线才能获得新值。 const ParamTable & params = parameter_.value(); const tact::ParameterValue & amplitude = params.get(\"source.amplitude\"); double a = std::get<double>(amplitude); ParamTable local = params; // 需要改时先拿到非 const 表 local.get(\"source.amplitude\") = 2.0; local.set(\"source.amplitude\", 2.0); // 改已有键，类型必须与建表时相同，并增加 generation   Parameter 是 Module，Timer<50>，建议声明在消费者之前，init 先填后绑。 调用端是 GlobalBus<ParamTable, Topic<\"ParamTopic\">>::ReadOnly。value() 返回当前表，再 get(\"a.b\")。 键缺失时 get 抛 std::runtime_error。ParameterValue 是 variant<bool, int, double, string, vector<double>>，读出具体类型用 std::get<T>。 只读句柄上的 get 返回 const ParameterValue &。非 const 的 ParamTable 上，get 返回可写引用，外界可以改这个变量。 运行期改值由 Parameter 写回总线。 改 YAML 不重编已有读取代码；只有真正使用新键的 Module 才加一行 get。 嵌套 map 展成点号键，如 ekf.outpost.radius。序列保持为一个键上的 vector<double>。角度按 YAML 原单位存放。  "
  ],
  [
    "parameters.html#s2",
    "参数与在线更新 / ParamTable::set",
    "ParamTable::set void set(const std::string& key, ParameterValue value) 只能更新已有键。键不存在或值类型发生变化时抛出 std::runtime_error。成功写入后 generation() 增加一次。直接修改可写引用不会增加计数。可用 contains(key) 预先检查键是否存在。 "
  ],
  [
    "parameters.html#s3",
    "参数与在线更新 / OmniScope JSON 命令",
    "OmniScope JSON 命令 使用已在目标上注册的 OmniScope RobotClient.send_json 发出以下负载。每条请求使用唯一的字符串 ID。 {\"param\":\"gain\",\"value\":4,\"request_id\":\"demo-1\"}  SDK 日志中的 tact.param.result 回显请求 ID 和结果。成功时带实际写入值，代表总线已更新。示例的 applied= 输出表示业务模块已读到对应数值。部署时应限制谁能注册到 OmniScope 控制通道。运行期只有 Parameter 写这条参数总线。 "
  ],
  [
    "parameters.html#s4",
    "参数与在线更新 / 源码位置",
    "源码位置 tact/component/parameter.hpptact/component/param_table.hpp "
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
    "类型与职责 类型 角色 Application 应用根节点，持有接线表和全局存储。 Initial 初始化共享状态。 Topic 编译期标签。规范写法 tact::Topic<\"Name\"> 。Port 上表示谁连谁；GlobalBus / LocalBus 上表示哪一份存储。两套不要混用。 IPlugin 组件基类。用户虚函数： init （一次性）、 run （一拍）、 spin_once / spin （生命周期）、 request_stop 。 init_tree 非虚，链顶 Application::init() 调用。诊断： struct_info （可读）、 struct_symbol （mangled）、 struct_for_view （可视化 JSON）。 info 已弃用。子表、层级标签、端口收集不是 public。Port/Memory/Trigger 热路径仍无虚函数。 Highest 链顶哨兵。不是组件，没有实例。Application 的 ParentType。 Plugin Plugin<Parent, Layer, Mixins...> 。聚合 IPlugin 与各 enable_*。 parent() / highest() 。 enable_memory enable_memory<Global> → memory<Type, Topic>() ； enable_memory<Local> → local<Type, Topic>() 。 enable_bus CreateGlobalBus / CreateLocalBus 成员。沿 parent() 追溯到对应 Memory。 enable_wire Application 的接线能力。持有本实例 PortBank。不是第四层组件。 PortBank 按 Topic 登记唯一 Out / In。用户不写这个类型。两个 Application 各有一份。 Module Module<Parent, Trig, Ports...> 。以无参 run 为契约。构造时把端口登记到 highest() 的 PortBank。 IPort 直连概念。只有 Type / Topic。无锁、无槽。现成实现在 tact/port/ 。 Port 流水线 InPort / OutPort （ send / get ，覆盖最新）；可靠 RequestPort / ResponsePort （ take / deliver ，槽深 1）。同一 Topic 两端必须同种。 Server 现成 Module。 RequestPort 收请求， serve 后 ResponsePort deliver 回复。与 Parameter 不同（请求-应答 vs 参数表）。 Parameter 现成 Module。启动时把 YAML 展平为 ParamTable 写入唯一一条 GlobalBus<ParamTable, Topic<\"ParamTopic\">> 。 get(key) 返回该键上变量的引用；运行期可按键改已有值。 Router 现成组件基类， layer::Router 。有 Port，无 Trigger、无线程。 DataFanout 分发， DataSelector 合并。 Device 现成组件基类， layer::Device 。Port（可空）+ Local Memory + 两种 Bus。无 Trigger、无 enable_thread 。框架不开线程。 Wire Port 按 Topic 配对后的实现边。用户 API 看不见，也不声明 Wire<Id> 。根在 Application 的 PortBank，不是进程级表。 check_application 编译期从带 PortsTuple 的组件（Module / Router / Device）收齐端口，校验 Topic 1-1 且 Type 相同。须在派生 App 里 static_assert 。 run 一拍计算。IPlugin 虚函数，默认空；用户 Module::run() 覆盖。无 Port 参数。不要叫 main。 init / init_tree 一次性准备。 init() 虚、默认空。 init_tree() 先本节点再子树；链顶 Application::init() 走完后才允许 run / spin。 spin_once Application：按登记顺序对每个子组件调 spin_once 。Module / Router：只调 run() ，不自动跑 Process。Device / Initial / Process：默认空。未 init 抛 logic_error 。 spin Application：给混了 enable_thread 的直接子组件各开一条线程跑 spin() ，阻塞到 request_stop 。Module： wait → run 循环（同 TaskLoop）。Initial / Router / Device / Process 不占框架线程。见 Thread.md 。 struct_info 多行字符串：App/Module/Process 树 + 链顶 Port 数据流。类型名 demangle，方便人读。 struct_symbol 同结构，类型名用 typeid().name() 原串（如 N9port_line14GenerateModuleE ）。 struct_for_view JSON：节点 id / layer / name / symbol / capabilities / trigger / ports / buses / memories / children 。链顶 links ： kind=port 为 1-1 实线， kind=bus 为 host 与 clients。消费方 tact/tools/view_struct.py 。编译时写到 build/struct/ 。 info 已弃用，等价 struct_info 。 ITrigger 触发设计基类。热路径无虚函数。 wait / request_stop 在组件上。 enable_trigger enable_trigger<Derived, Trig> 。Trig 带 DriveTopic 时 wait 转到 wait_for_input<DriveTopic> 。 TaskLoop Input / Signal 的内核循环： wait → run ，直到 request_stop 。SelfTrigger 不要用。 SelfTrigger 自触发。框架不管 wait；相机/串口自己循环。 Timer Timer<Count, Period=milli> ，SelfTrigger 派生。 Period 可以是 ratio 或 chrono duration。 Timer<2> / Timer<2, milliseconds> 为 2ms， Timer<1, ratio<1>> / Timer<1, seconds> 为 1s。用户 run() 必须写 this->Trigger::period() 。 InputTrigger 预设。 InputTrigger<Topic> ， DriveTopic = Topic 。 wait 听该入端（ InPort 或 RequestPort ）的 generation。 SignalTrigger 信号触发。Module 公开 notify() ； wait 可跨线程被叫醒。 IMemory 存储设计基类。热路径无虚函数。不是用户写的成员类型。 GlobalBus GlobalBus<Type, Topic> * 。跨模块访问口。与对应 GlobalMemory 是同一对象。 put(t,h) / at(t) 。 LocalBus LocalBus<Type, Topic> * 。模块内访问口。与对应 LocalMemory 是同一对象。 put(h) / get() 。 GlobalMemory GlobalMemory<Type, Topic> 。Bank 懒创建。继承 GlobalBus。用户不写这个类型。 LocalMemory LocalMemory<Type, Topic> 。Bank 懒创建。继承 LocalBus。用户不写这个类型。 Channel 某一份 GlobalMemory 内部的时间表，不是用户 API，也不是 Port。 DataHandle 类内成员与存储共享量用的只读句柄。零拷贝指 move 进槽或共享 shared_ptr ，不拷 T 。 Process Process<Parent> 。无 Port、无 Trigger、无线程。 parent() 追溯。由父 Module run() 同步调用。 "
  ],
  [
    "symbols.html#s1",
    "类型与能力索引 / 源码位置",
    "源码位置 tact/tact.hpp "
  ]
];
