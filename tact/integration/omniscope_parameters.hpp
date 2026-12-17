#ifndef TACT_INTEGRATION_OMNISCOPE_PARAMETERS_HPP
#define TACT_INTEGRATION_OMNISCOPE_PARAMETERS_HPP

#include <omniscope/omniscope.hpp>

#include "tact/component/module.hpp"
#include "tact/integration/live_parameters.hpp"
#include "tact/trigger/timer.hpp"

namespace tact {

/// 周期性消费 OmniScope 的通用 JSON 队列。一个进程只装配一个队列消费者。
/// @tparam Parent 持有参数总线的应用。
template <typename Parent>
class OmniScopeParameters : public Module<Parent, Timer<10>> {
 public:
  /// @param parent 应用。
  /// @param parameters 由 ParaServer 初始化的注册表，须活到 spin 结束。
  OmniScopeParameters(Parent& parent, LiveParameters& parameters)
      : Module<Parent, Timer<10>>(parent), parameters_(parameters) {}

  /// 每拍限制处理数量，避免持续输入阻止停机。调用方负责 SDK 的初始化与关闭。
  void run() override {
    LiveParameters::Json msg;
    for (int i = 0; i < 32 && !this->stopped() && omniscope::poll_json(msg);
         ++i) {
      if (const auto reply = parameters_.Apply(msg)) {
        omniscope::info("{}", reply->dump());
      }
    }
  }

 private:
  LiveParameters& parameters_;
};

}  // namespace tact

#endif  // TACT_INTEGRATION_OMNISCOPE_PARAMETERS_HPP
