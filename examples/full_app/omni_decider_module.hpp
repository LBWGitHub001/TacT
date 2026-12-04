#ifndef AUTO_AIM_EXAMPLES_FULL_APP_OMNI_DECIDER_MODULE_HPP
#define AUTO_AIM_EXAMPLES_FULL_APP_OMNI_DECIDER_MODULE_HPP

#include <atomic>

#include "bus_util.hpp"
#include "framework/preset/module/module.hpp"
#include "framework/preset/memory/memory.hpp"
#include "stages.hpp"
#include "topics.hpp"

namespace full_app
{

/// 全向决策。自触发：每圈读两路最新检测结果，选出优先目标写进决策槽，供 AimTracker 取用。
/// 对应真实 Decider 的 sort / decide。
///
/// @tparam App 上层 App 层组件
template <typename App>
struct OmniDeciderModule : tact::Module<App, tact::SelfTrigger>
{
  using Base = tact::Module<App, tact::SelfTrigger>;
  using typename Base::GlobalAccess;

  tact::GlobalBus<OmniDetection, Omni0Latest> & omni0;
  tact::GlobalBus<OmniDetection, Omni1Latest> & omni1;
  tact::GlobalBus<OmniDecision, DecidedOmniLatest> & decided;
  DecideStage<OmniDeciderModule<App>> decide;

  std::atomic<int> decisions{0};
  std::atomic<int> valid_decisions{0};

  explicit OmniDeciderModule(App & app)
      : Base(app),
        omni0(this->GlobalAccess::template CreateGlobalBus<OmniDetection, Omni0Latest>()),
        omni1(this->GlobalAccess::template CreateGlobalBus<OmniDetection, Omni1Latest>()),
        decided(this->GlobalAccess::template CreateGlobalBus<OmniDecision, DecidedOmniLatest>()),
        decide(*this)
  {}

  void run()
  {
    const OmniDetection a = get_latest(omni0).value_or(OmniDetection{});
    const OmniDetection b = get_latest(omni1).value_or(OmniDetection{});
    const OmniDecision d = decide.process.apply(a, b);
    put_latest(decided, d);
    decisions.fetch_add(1);
    if (d.valid) {
      valid_decisions.fetch_add(1);
    }
  }
};

}  // namespace full_app

#endif  // AUTO_AIM_EXAMPLES_FULL_APP_OMNI_DECIDER_MODULE_HPP
