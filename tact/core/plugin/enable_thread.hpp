#ifndef TACT_CORE_PLUGIN_ENABLE_THREAD_HPP
#define TACT_CORE_PLUGIN_ENABLE_THREAD_HPP

#include "tact/core/plugin/iplugin.hpp"

namespace tact
{

/// 本组件可被 `Application::spin()` 开一条内核线程跑 `spin()`。
///
/// 只有 `layer::Module` 允许混入：框架创建并 join 这条线程。Device 的
/// 自持线程不走本能力。用户不直接调 `owns_thread()`；诊断 JSON 的
/// `capabilities` 会出现 `thread`。
class enable_thread : public thread_capability
{};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_THREAD_HPP
