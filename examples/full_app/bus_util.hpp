#ifndef AUTO_AIM_EXAMPLES_FULL_APP_BUS_UTIL_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_BUS_UTIL_HPP

#include <optional>

#include "framework/core/data/timestamp.hpp"
#include "framework/core/memory/bus.hpp"
#include "framework/preset/memory/memory.hpp"

namespace full_app
{

/// 「最新值」用法：固定用同一个时间戳写入，GlobalMemory 的同戳覆盖语义正好是覆写当前槽。
/// 只给 Mode / Command 这类不需要按时间对齐的量用；云台姿态这类要对齐的量走真实时间戳。
inline const tact::Timestamp kLatest{0};

template <typename T, typename Topic>
void put_latest(tact::GlobalBus<T, Topic> & bus, const T & value)
{
  bus.put(kLatest, value);
}

template <typename T, typename Topic>
std::optional<T> get_latest(const tact::GlobalBus<T, Topic> & bus)
{
  auto handle = bus.at(kLatest);
  if (!handle) {
    return std::nullopt;
  }
  return *handle->get();
}

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_BUS_UTIL_HPP
