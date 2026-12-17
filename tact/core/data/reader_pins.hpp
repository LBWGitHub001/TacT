#ifndef TACT_CORE_DATA_READER_PINS_HPP
#define TACT_CORE_DATA_READER_PINS_HPP

#include <memory>
#include <utility>
#include <vector>

#include "tact/core/data/data_handle.hpp"

namespace tact::detail {

/// 为返回裸指针的接口保留每个读线程最近一次读取的载荷。
/// 每个端口或时间表独立持有一组槽，调用方用该对象的互斥量保护访问。
/// @tparam T 只读载荷类型
template <typename T>
class ReaderPins {
 public:
  /// 更新当前线程的槽。线程退出后令牌失效，后续读者可复用该槽。
  /// @param sample 本次读取的共享句柄，空句柄会清除原有保护。
  /// @return 在当前线程下一次更新此槽、线程退出或宿主销毁前有效的指针。
  const T* Pin(DataHandle<T> sample) {
    // 线程 ID 可被系统复用。弱引用区分新旧线程，也不延长线程令牌寿命。
    static thread_local const auto token = std::make_shared<Token>();
    Slot* available = nullptr;
    for (auto& slot : slots_) {
      if (slot.owner.expired()) {
        available = &slot;
      } else if (!slot.owner.owner_before(token) &&
                 !token.owner_before(slot.owner)) {
        slot.sample = std::move(sample);
        return slot.sample.get();
      }
    }
    if (available == nullptr) {
      slots_.push_back({token, std::move(sample)});
      return slots_.back().sample.get();
    }
    *available = {token, std::move(sample)};
    return available->sample.get();
  }

 private:
  struct Token {};
  struct Slot {
    std::weak_ptr<Token> owner;
    DataHandle<T> sample;
  };
  std::vector<Slot> slots_;
};

}  // namespace tact::detail

#endif  // TACT_CORE_DATA_READER_PINS_HPP
