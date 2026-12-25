# TacT 2.0 诊断覆盖矩阵

目录包含 69 个编号。下表记录实际源码引用和可复查的测试线索。源码引用只能说明存在对应编号，无法证明所有分支和正反例均已通过。当前没有完整的 138 项行为验收报告。

执行 `python3 tact/tools/doctor.py check` 核对目录与源码。运行 `ctest --test-dir build --output-on-failure` 复查已注册测试。编号的使用条件与修复建议见[诊断指南](Diagnostics.md)。

| 编号 | 含义 | 实现位置 | 测试或复现线索 |
|---|---|---|---|
| [TACT-E1001](api/Diagnostics.html#TACT-E1001) | 输入缺少输出端 | [check_application.hpp](../tact/core/check/check_application.hpp)、[port_bank.hpp](../tact/port/port_bank.hpp) | app_missing_out |
| [TACT-E1002](api/Diagnostics.html#TACT-E1002) | 输出缺少输入端 | [check_application.hpp](../tact/core/check/check_application.hpp)、[port_bank.hpp](../tact/port/port_bank.hpp) | app_missing_in |
| [TACT-E1003](api/Diagnostics.html#TACT-E1003) | 同一 Topic 有多个输出 | [check_application.hpp](../tact/core/check/check_application.hpp)、[port_bank.hpp](../tact/port/port_bank.hpp) | app_two_out |
| [TACT-E1004](api/Diagnostics.html#TACT-E1004) | 同一 Topic 有多个输入 | [check_application.hpp](../tact/core/check/check_application.hpp)、[port_bank.hpp](../tact/port/port_bank.hpp) | app_two_in |
| [TACT-E1005](api/Diagnostics.html#TACT-E1005) | 两端载荷类型不同 | [check_application.hpp](../tact/core/check/check_application.hpp)、[port_bank.hpp](../tact/port/port_bank.hpp) | app_type_mismatch |
| [TACT-E1006](api/Diagnostics.html#TACT-E1006) | 普通端口与可靠端口混接 | [check_application.hpp](../tact/core/check/check_application.hpp)、[port_bank.hpp](../tact/port/port_bank.hpp) | port_kind_mismatch |
| [TACT-E1007](api/Diagnostics.html#TACT-E1007) | 同一组件重复声明 Topic | [check_module.hpp](../tact/core/check/check_module.hpp)、[check_application.hpp](../tact/core/check/check_application.hpp)、[router.hpp](../tact/component/router.hpp)、[device.hpp](../tact/component/device.hpp) | module_duplicate_topic |
| [TACT-E1008](api/Diagnostics.html#TACT-E1008) | 读取未声明的输入 | [enable_port.hpp](../tact/core/plugin/enable_port.hpp) | get_unknown_topic |
| [TACT-E1009](api/Diagnostics.html#TACT-E1009) | 写入未声明的输出 | [enable_port.hpp](../tact/core/plugin/enable_port.hpp) | send_unknown_topic |
| [TACT-E1010](api/Diagnostics.html#TACT-E1010) | 发送值不能按端口契约构造载荷 | [enable_port.hpp](../tact/core/plugin/enable_port.hpp) | send_bad_payload |
| [TACT-E1011](api/Diagnostics.html#TACT-E1011) | 收发函数与端口类别不符 | [enable_port.hpp](../tact/core/plugin/enable_port.hpp) | send_on_reliable |
| [TACT-E1012](api/Diagnostics.html#TACT-E1012) | Topic 名称为空 | [topic.hpp](../tact/core/data/topic.hpp) | empty_topic |
| [TACT-E2001](api/Diagnostics.html#TACT-E2001) | 类型不满足触发器契约 | [check_module.hpp](../tact/core/check/check_module.hpp)、[check_trigger.hpp](../tact/core/check/check_trigger.hpp)、[enable_trigger.hpp](../tact/core/plugin/enable_trigger.hpp) | bad_trigger |
| [TACT-E2002](api/Diagnostics.html#TACT-E2002) | Listen 指定的名字在本组件不存在 | [check_module.hpp](../tact/core/check/check_module.hpp)、[enable_port.hpp](../tact/core/plugin/enable_port.hpp) | input_trigger_zero_in |
| [TACT-E2003](api/Diagnostics.html#TACT-E2003) | Listen 指向输出端 | [check_module.hpp](../tact/core/check/check_module.hpp)、[enable_port.hpp](../tact/core/plugin/enable_port.hpp) | listen_on_out |
| [TACT-E2004](api/Diagnostics.html#TACT-E2004) | Timer 周期不为正 | [timer.hpp](../tact/trigger/timer.hpp) | timer_zero |
| [TACT-E2005](api/Diagnostics.html#TACT-E2005) | 自定义触发器缺少必要接口 | 尚无独立编号检测 | — |
| [TACT-E2006](api/Diagnostics.html#TACT-E2006) | 不允许调度的组件声明了触发器 | [plugin.hpp](../tact/core/plugin/plugin.hpp) | device_enable_trigger |
| [TACT-E2007](api/Diagnostics.html#TACT-E2007) | 驱动端存在，但不满足所选触发器的输入契约 | 尚无独立编号检测 | — |
| [TACT-E2008](api/Diagnostics.html#TACT-E2008) | 等待或停机接口存在但不可按约定调用 | 尚无独立编号检测 | — |
| [TACT-E3001](api/Diagnostics.html#TACT-E3001) | Process 的直接父组件不是 Module | [process.hpp](../tact/component/process.hpp) | process_bad_parent |
| [TACT-E3002](api/Diagnostics.html#TACT-E3002) | Module 挂载层级非法 | [module.hpp](../tact/component/module.hpp) | Module 挂 Process |
| [TACT-E3003](api/Diagnostics.html#TACT-E3003) | Device 申请框架调度线程 | [plugin.hpp](../tact/core/plugin/plugin.hpp) | device_enable_thread |
| [TACT-E3004](api/Diagnostics.html#TACT-E3004) | Router 声明独立触发器 | [plugin.hpp](../tact/core/plugin/plugin.hpp) | router_enable_trigger |
| [TACT-E3005](api/Diagnostics.html#TACT-E3005) | Initial 声明不允许的运行能力 | [plugin.hpp](../tact/core/plugin/plugin.hpp) | initial_enable_thread |
| [TACT-E3006](api/Diagnostics.html#TACT-E3006) | 要求执行业务的模块没有覆盖 run | 尚无独立编号检测 | — |
| [TACT-E3007](api/Diagnostics.html#TACT-E3007) | 期望覆盖的 run 签名错误 | 尚无独立编号检测 | — |
| [TACT-E3008](api/Diagnostics.html#TACT-E3008) | 期望覆盖的 init 签名错误 | 尚无独立编号检测 | — |
| [TACT-E3009](api/Diagnostics.html#TACT-E3009) | 装配参数无法构造组件 | [application.hpp](../tact/component/application.hpp) | component_args、DerivedAppAndTypedArguments |
| [TACT-E3010](api/Diagnostics.html#TACT-E3010) | 使用其他非法能力组合 | [plugin.hpp](../tact/core/plugin/plugin.hpp) | router_enable_thread |
| [TACT-E4001](api/Diagnostics.html#TACT-E4001) | 约定为同一资源的同名槽声明了不同类型 | [memory_bank.hpp](../tact/core/memory/memory_bank.hpp) | 同 Topic 不同类型 |
| [TACT-E4002](api/Diagnostics.html#TACT-E4002) | 在没有局部存储宿主的层级使用 LocalBus | [enable_bus.hpp](../tact/core/plugin/enable_bus.hpp) | 无 Local 宿主 |
| [TACT-E4003](api/Diagnostics.html#TACT-E4003) | 使用只读句柄写入 | C++ 原生访问约束，未提供独立编号 | — |
| [TACT-E4004](api/Diagnostics.html#TACT-E4004) | 使用只写句柄读取 | C++ 原生访问约束，未提供独立编号 | — |
| [TACT-E4005](api/Diagnostics.html#TACT-E4005) | 非法升级访问权限 | C++ 原生访问约束，未提供独立编号 | — |
| [TACT-E4006](api/Diagnostics.html#TACT-E4006) | 明确要求单写者的槽存在多个持续写者 | 尚无独立编号检测 | — |
| [TACT-E4007](api/Diagnostics.html#TACT-E4007) | 已证明必需槽没有任何合法来源 | 尚无独立编号检测 | — |
| [TACT-E4008](api/Diagnostics.html#TACT-E4008) | 初始值类型与资源声明冲突 | 尚无独立编号检测 | — |
| [TACT-E4009](api/Diagnostics.html#TACT-E4009) | 句柄未绑定或绑定到错误作用域 | [format.hpp](../tact/core/diag/format.hpp) | unbound handle |
| [TACT-E5001](api/Diagnostics.html#TACT-E5001) | 请求了不支持的参数类型 | [param_table.hpp](../tact/component/param_table.hpp) | 不支持的 get_as<float> |
| [TACT-E5002](api/Diagnostics.html#TACT-E5002) | 必需键不存在 | [param_table.hpp](../tact/component/param_table.hpp) | ReaderAndSchemaDiagnostics |
| [TACT-E5003](api/Diagnostics.html#TACT-E5003) | 实际类型与读取类型不同 | [param_table.hpp](../tact/component/param_table.hpp) | ReaderAndSchemaDiagnostics |
| [TACT-E5004](api/Diagnostics.html#TACT-E5004) | 参数读取器尚未绑定 | [param_table.hpp](../tact/component/param_table.hpp) | ReaderAndSchemaDiagnostics |
| [TACT-E5005](api/Diagnostics.html#TACT-E5005) | 没有可用的参数提供者 | [param_table.hpp](../tact/component/param_table.hpp) | ReaderAndSchemaDiagnostics |
| [TACT-E5006](api/Diagnostics.html#TACT-E5006) | 参数值超出已声明范围 | [param_table.hpp](../tact/component/param_table.hpp) | ReaderAndSchemaDiagnostics |
| [TACT-E5007](api/Diagnostics.html#TACT-E5007) | 同一键被声明为不同类型 | [param_table.hpp](../tact/component/param_table.hpp) | ReaderAndSchemaDiagnostics |
| [TACT-E5008](api/Diagnostics.html#TACT-E5008) | 运行期更新试图改变原类型 | [param_table.hpp](../tact/component/param_table.hpp) | ParamTable::set 类型变化 |
| [TACT-E6001](api/Diagnostics.html#TACT-E6001) | 封闭的等待链没有可达的首个事件 | [check_wait.hpp](../tact/core/check/check_wait.hpp)、[iplugin.hpp](../tact/core/plugin/iplugin.hpp) | wait_cycle、ActualCycleNeedsRealSeed、InitialSendBreaksCycle、ExternalSourceIsUnverified |
| [TACT-W1001](api/Diagnostics.html#TACT-W1001) | 发送时选中可能昂贵的复制路径 | [response_port.hpp](../tact/port/response_port.hpp)、[out_port.hpp](../tact/port/out_port.hpp) | 左值 send 与右值 send |
| [TACT-W1002](api/Diagnostics.html#TACT-W1002) | 大型或复制代价高的载荷反复按值传递 | 尚无独立编号检测 | — |
| [TACT-W1003](api/Diagnostics.html#TACT-W1003) | 高频路径反复创建独立共享块 | 尚无独立编号检测 | — |
| [TACT-W1004](api/Diagnostics.html#TACT-W1004) | 定时周期低于项目配置的合理下限 | [module.hpp](../tact/component/module.hpp) | TimerBudgetAndExemption |
| [TACT-W1005](api/Diagnostics.html#TACT-W1005) | SelfTrigger 没有可见的阻塞点 | 尚无独立编号检测 | — |
| [TACT-W1006](api/Diagnostics.html#TACT-W1006) | 独立线程数超过项目预算 | [iplugin.hpp](../tact/core/plugin/iplugin.hpp) | ThreadCountAndShutdownBudgets |
| [TACT-W1007](api/Diagnostics.html#TACT-W1007) | 历史槽容量超过存储预算 | 尚无独立编号检测 | — |
| [TACT-W1008](api/Diagnostics.html#TACT-W1008) | 多个写者可能竞争同一资源 | 尚无独立编号检测 | — |
| [TACT-W1009](api/Diagnostics.html#TACT-W1009) | 全局资源只在单个模块内使用 | 尚无独立编号检测 | — |
| [TACT-W1010](api/Diagnostics.html#TACT-W1010) | 高频任务依赖同步等待或可靠交付 | 尚无独立编号检测 | — |
| [TACT-W1011](api/Diagnostics.html#TACT-W1011) | 普通输出端口缺少输入端 | [port_bank.hpp](../tact/port/port_bank.hpp)、[doctor.py](../tact/tools/doctor.py) | ApplicationInitRejectsMissingPeer |
| [TACT-W2001](api/Diagnostics.html#TACT-W2001) | 应周期运行的模块长期没有执行 | 尚无独立编号检测 | — |
| [TACT-W2002](api/Diagnostics.html#TACT-W2002) | 执行耗时持续超过配置的周期预算 | [module.hpp](../tact/component/module.hpp) | warning_W2002，教程 36 |
| [TACT-W2003](api/Diagnostics.html#TACT-W2003) | 预期活跃的输入长期没有更新 | 尚无独立编号检测 | — |
| [TACT-W2004](api/Diagnostics.html#TACT-W2004) | 输入跳过的更新比例超过业务阈值 | [in_port.hpp](../tact/port/in_port.hpp) | 教程 31 开启统计，DistinctVersionsAndSkips 核对计数 |
| [TACT-W2005](api/Diagnostics.html#TACT-W2005) | 可靠交付等待超过预算 | [response_port.hpp](../tact/port/response_port.hpp) | warning_W2005，教程 37 |
| [TACT-W2006](api/Diagnostics.html#TACT-W2006) | 时间戳查询连续未命中 | 尚无独立编号检测 | — |
| [TACT-W2007](api/Diagnostics.html#TACT-W2007) | 收到早于最后写入时刻的时间戳 | 尚无独立编号检测 | — |
| [TACT-W2008](api/Diagnostics.html#TACT-W2008) | 高频执行但业务进度长期不变 | 尚无独立编号检测 | — |
| [TACT-W2009](api/Diagnostics.html#TACT-W2009) | 停机等待超过预算 | [iplugin.hpp](../tact/core/plugin/iplugin.hpp) | ThreadCountAndShutdownBudgets |
| [TACT-W2010](api/Diagnostics.html#TACT-W2010) | 执行间隔或耗时抖动超过预算 | 尚无独立编号检测 | — |
