#ifndef AUTO_AIM_EXAMPLES_FULL_APP_STR_BUS_UTIL_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_STR_BUS_UTIL_HPP

#include <optional>

#include "tact/tact.hpp"

namespace full_app_str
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
void put_latest(tact::GlobalBus<T, Topic> * bus, const T & value)
{
  put_latest(*bus, value);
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

template <typename T, typename Topic>
std::optional<T> get_latest(const tact::GlobalBus<T, Topic> * bus)
{
  return get_latest(*bus);
}

}  // namespace full_app_str

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_STR_BUS_UTIL_HPP
