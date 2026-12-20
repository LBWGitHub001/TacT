#ifndef TACT_EXAMPLES_SERVER_APP_CALLER_MODULE_HPP
#define TACT_EXAMPLES_SERVER_APP_CALLER_MODULE_HPP

#include <atomic>
#include <chrono>

#include "tact/tact.hpp"
#include "types.hpp"

namespace server_app
{

struct Application;

/// 计时调用端。DoubleRequest 上 deliver 请求，DoubleResponse 上 take 回复。
///
/// 本拍先 `take` 上一份回复，再 `deliver` 下一次请求。`deliver` 等到 Server `take`。
struct CallerModule : tact::Module<Application, tact::Timer<10, std::chrono::milliseconds>,
                                   tact::ResponsePort<Query, tact::Topic<"DoubleRequest">>,
                                   tact::RequestPort<Reply, tact::Topic<"DoubleResponse">>>
{
  using Base = tact::Module<Application, tact::Timer<10, std::chrono::milliseconds>,
                            tact::ResponsePort<Query, tact::Topic<"DoubleRequest">>,
                            tact::RequestPort<Reply, tact::Topic<"DoubleResponse">>>;

  std::atomic<int> last_n{-1};
  std::atomic<int> last_value{-1};
  std::atomic<int> count{0};
  int sent = 0;

  /// @param parent 装配根
  explicit CallerModule(Application & parent);

  void run() override;
};

}  // namespace server_app

#endif  // TACT_EXAMPLES_SERVER_APP_CALLER_MODULE_HPP
