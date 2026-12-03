#ifndef AUTO_AIM_EXAMPLES_FULL_APP_BUS_UTIL_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_BUS_UTIL_HPP

#include <optional>

#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"
#include "framework/memory/bus.hpp"

namespace full_app
{

/// 「最新值」用法：固定用同一个时间戳写入，GlobalMemory 的同戳覆盖语义正好是覆写当前槽。
/// 只给 Mode / Command 这类不需要按时间对齐的量用；云台姿态这类要对齐的量走真实时间戳。
inline const refactor::Timestamp kLatest{0};

template <typename T, typename Topic>
void put_latest(refactor::GlobalBus<T, Topic> & bus, const T & value)
{
  bus.put(kLatest, refactor::DataHandle<T>(value));
}

template <typename T, typename Topic>
std::optional<T> get_latest(const refactor::GlobalBus<T, Topic> & bus)
{
  auto handle = bus.at(kLatest);
  if (!handle) {
    return std::nullopt;
  }
  return *handle->get();
}

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_BUS_UTIL_HPP
