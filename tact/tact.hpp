#ifndef TACT_TACT_HPP
#define TACT_TACT_HPP

/// 用户侧一次收齐：组件、端口、存储、触发器。
///
/// core / component / memory / trigger 内部不要 include 本文件。
/// 仍可按目录细拆 include。`CreateGlobalBus` 已带上 `memory.hpp`。
/// `ParaServer` / `ParamTable` 只在链接 `tact::yaml`（`TACT_WITH_YAML`）时带上。

#include "tact/core/check/check_application.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/memory/memory.hpp"
#include "tact/port/ports.hpp"
#include "tact/trigger/timer.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "tact/trigger/impl/task_loop.hpp"
#include "tact/component/module.hpp"
#include "tact/component/process.hpp"
#include "tact/component/initial.hpp"
#include "tact/component/parameter.hpp"
#include "tact/component/server.hpp"
#include "tact/component/device.hpp"
#include "tact/component/data_fanout.hpp"
#include "tact/component/data_selector.hpp"
#include "tact/component/config_path.hpp"

#ifdef TACT_WITH_YAML
#include "tact/component/para_server.hpp"
#include "tact/component/param_table.hpp"
#include "tact/component/param_table_server.hpp"
#include "tact/component/param_table_module.hpp"
#endif

#endif  // TACT_TACT_HPP
