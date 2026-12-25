#ifndef TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP
#define TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <utility>

#include "tact/core/check/check_trigger.hpp"
#include "tact/core/plugin/iplugin.hpp"
#include "tact/core/port/doorbell.hpp"

namespace tact
{

/// 本组件可执行。公开继承 Trig，wait / notify 在组件上。
///
/// 只有 Module 可混入（框架线程的停车位）。带 DriveTopic 的 Trig：wait
/// 转到 Derived 的 wait_for_input<DriveTopic>。SignalTrigger 的 wait /
/// notify / request_stop 在基类上，可跨线程。SelfTrigger 的 wait 为空操作。
/// Timer 派生覆盖 wait。
///
/// @tparam Derived 完整组件（CRTP，通常是 Module）
/// @tparam Trig 契约 Trigger，或带 DriveTopic / DriveTopics 的预设 Trigger
template <typename Derived, typename Trig, typename Enable = void>
class enable_trigger : public trigger_capability, public Trig
{
  static_assert(check_trigger<Trig>(), "[TACT-E2001] 类型不满足触发器契约");

 public:
  using TriggerType = Trig;
};

/// Trig 声明了 DriveTopic：wait 听该 Topic 的 InPort generation。
template <typename Derived, typename Trig>
class enable_trigger<Derived, Trig, std::enable_if_t<has_drive_topic_v<Trig>>>
  : public trigger_capability, public Trig
{
  static_assert(check_trigger<Trig>(), "[TACT-E2001] 类型不满足触发器契约");

 public:
  using TriggerType = Trig;
  using DriveTopic = typename Trig::DriveTopic;

  /// 等到 DriveTopic 门铃更新，或 request_stop。
  void wait()
  {
    static_cast<Derived &>(*this).template wait_for_input<DriveTopic>();
  }

  /// @return DriveTopic 对应 InPort 的 generation
  std::uint64_t input_generation() const
  {
    return static_cast<const Derived &>(*this).template port_generation<DriveTopic>();
  }
};

/// Trig 声明了 DriveTopics：使用共享 Doorbell 等待任意一个（ListenAny）或全部（ListenAll）输入就绪。
template <typename Derived, typename Trig>
class enable_trigger<
  Derived,
  Trig,
  std::enable_if_t<has_drive_topics_v<Trig> && !has_drive_topic_v<Trig>>>
  : public trigger_capability, public Trig
{
  static_assert(check_trigger<Trig>(), "[TACT-E2001] 类型不满足触发器契约");

  static constexpr std::size_t kSize = std::tuple_size_v<typename Trig::DriveTopics>;

  template <std::size_t... Is>
  void attach_all_impl(Derived & self, std::index_sequence<Is...>)
  {
    (self.template attach_port_doorbell<std::tuple_element_t<Is, typename Trig::DriveTopics>>(
       &doorbell_),
     ...);
  }

  template <std::size_t... Is>
  std::array<std::uint64_t, kSize> read_gens_impl(
    const Derived & self, std::index_sequence<Is...>) const
  {
    return std::array<std::uint64_t, kSize>{
      self.template port_generation<std::tuple_element_t<Is, typename Trig::DriveTopics>>()...};
  }

  template <std::size_t... Is>
  const std::type_info * pending_topic_impl(
    const Derived & self, std::index_sequence<Is...>) const
  {
    const auto gens = read_gens_impl(self, std::index_sequence<Is...>{});
    const std::array<const std::type_info *, kSize> types{
      &typeid(std::tuple_element_t<Is, typename Trig::DriveTopics>)...};
    if constexpr (Trig::wait_all) {
      for (std::size_t i = 0; i < kSize; ++i) {
        if (gens[i] == 0) {
          return types[i];
        }
      }
      return nullptr;
    } else {
      for (std::size_t i = 0; i < kSize; ++i) {
        if (gens[i] != 0) {
          return nullptr;
        }
      }
      return kSize > 0 ? types[0] : nullptr;
    }
  }

 public:
  using TriggerType = Trig;
  using DriveTopics = typename Trig::DriveTopics;

  void bind_drive_doorbells()
  {
    attach_all_impl(static_cast<Derived &>(*this), std::make_index_sequence<kSize>{});
  }

  void wait()
  {
    const auto & self = static_cast<const Derived &>(*this);
    while (!this->stopped()) {
      const std::uint64_t seq = doorbell_.sequence();
      const auto cur = read_gens_impl(self, std::make_index_sequence<kSize>{});
      bool ready = false;
      if constexpr (Trig::wait_all) {
        ready = true;
        for (std::size_t i = 0; i < kSize; ++i) {
          if (cur[i] <= last_gens_[i]) {
            ready = false;
            break;
          }
        }
      } else {
        for (std::size_t i = 0; i < kSize; ++i) {
          if (cur[i] > last_gens_[i]) {
            ready = true;
            break;
          }
        }
      }
      if (ready) {
        last_gens_ = cur;
        return;
      }
      doorbell_.wait(seq);
    }
  }

  void request_stop()
  {
    ITrigger::request_stop();
    doorbell_.stop();
  }

  const std::type_info * pending_drive_topic() const
  {
    return pending_topic_impl(
      static_cast<const Derived &>(*this), std::make_index_sequence<kSize>{});
  }

 private:
  Doorbell doorbell_;
  std::array<std::uint64_t, kSize> last_gens_{};
};

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_ENABLE_TRIGGER_HPP
