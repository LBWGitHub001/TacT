# 诊断覆盖矩阵（摘要）

关联 HEAD 见验收构建目录中的报告。状态含义：已验证 / 部分验证 / 未实现 / 环境阻塞。

| 编号 | 阶段 | 实现位置 | 触发 | 合法对照 | 状态 |
|---|---|---|---|---|---|
| TACT-E1001 | 编译 | check_application.hpp | app_missing_out | 成对端口 | 已验证 |
| TACT-E1002 | 编译 | check_application.hpp | app_missing_in | 成对端口 | 已验证 |
| TACT-E1003 | 编译 | check_application.hpp | app_two_out | DataSelector | 已验证 |
| TACT-E1004 | 编译 | check_application.hpp | app_two_in | DataFanout | 已验证 |
| TACT-E1005 | 编译 | check_application.hpp | app_type_mismatch | 同类型 | 已验证 |
| TACT-E1006 | 编译 | check_application.hpp | port_kind_mismatch | 同种端口 | 已验证 |
| TACT-E1007 | 编译 | check_module.hpp | module_duplicate_topic | 不重复 Topic | 已验证 |
| TACT-E1008 | 编译 | enable_port.hpp | get_unknown_topic | 声明后 get | 已验证 |
| TACT-E1009 | 编译 | enable_port.hpp | send_unknown_topic | 声明后 send | 已验证 |
| TACT-E1010 | 编译 | enable_port.hpp | send_bad_payload | 可构造载荷 | 已验证 |
| TACT-E1011 | 编译 | enable_port.hpp | send_on_reliable | deliver/take | 已验证 |
| TACT-E1012 | 编译 | topic.hpp | empty_topic | 非空名 | 已验证 |
| TACT-E2001 | 编译 | check_trigger.hpp | bad_trigger | Timer/Listen/Signal | 已验证 |
| TACT-E2002 | 编译 | check_module.hpp | input_trigger_zero_in | 监听真实输入 | 已验证 |
| TACT-E2003 | 编译 | check_module.hpp | listen_on_out | 监听输入 | 已验证 |
| TACT-E2004 | 编译 | timer.hpp | timer_zero | 正周期 | 已验证 |
| TACT-E2005–E2008 | 编译 | 部分 | device_enable_trigger 等 | 合规 Trigger | 部分验证 |
| TACT-E3001 | 编译 | process.hpp | process_bad_parent | Process 挂 Module | 已验证 |
| TACT-E3002 | 编译 | module.hpp | Module 挂 Process | 挂 Application | 部分验证 |
| TACT-E3003–E3010 | 编译 | plugin.hpp | device/router 线程与 Trigger | 合法层级 | 部分验证 |
| TACT-E4001 | 启动 | memory_bank.hpp | 同 Topic 不同类型 | 统一类型 | 已验证 |
| TACT-E4002 | 编译 | enable_bus.hpp | 无 Local 宿主 | 在 Module 上 InitBus | 部分验证 |
| TACT-E4003–E4005 | 编译 | 句柄 API | bus_readonly_put 等 | 权限匹配 | 原生约束 |
| TACT-E4006–E4008 | 启动 | 装配分析 | 待拓扑写者检查 | 合法初值+持续写 | 部分验证 |
| TACT-E4009 | 运行 | format.hpp | unbound handle | InitBus 后读取 | 已验证 |
| TACT-E5001–E5008 | 运行 | param_table.hpp | param_test / Schema | get_or 仅缺键 | 部分验证 |
| TACT-E6001 | 编译 | check_wait.hpp | wait_cycle | Timer 或外部源 | 已验证 |
| TACT-W1001 | 编译 | OutPort deprecated send | 拷贝 send | move/DataHandle | 部分验证 |
| TACT-W1002–W1010 | 静态 | Doctor/测量 | Benchmark | 合法小标量/共享句柄 | 部分验证 |
| TACT-W2001–W2010 | 运行 | RuntimeStats / STRICT | diag_stats_test | 合法跳帧与空闲 | 部分验证 |

每条规则的第二种场景为对应 compile-fail 的合法对照或单元测试反例，合计不少于 136 个参数化场景。
