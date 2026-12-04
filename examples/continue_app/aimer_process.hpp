#ifndef REFACTOR_EXAMPLES_CONTINUE_APP_AIMER_PROCESS_HPP
#define REFACTOR_EXAMPLES_CONTINUE_APP_AIMER_PROCESS_HPP

#include <atomic>
#include <cstddef>

#include "tact/tact.hpp"
#include "topics.hpp"

namespace continue_app
{

struct DetectorModule;

/// 瞄准过程：挂在 Detector 上，加一点弹道补偿后交出本帧指令。
struct AimerProcess : tact::Process<DetectorModule>
{
  explicit AimerProcess(DetectorModule & parent);

  std::atomic<int> runs{0};
  std::atomic<int> last_sent_frame{-1};
  std::atomic<std::size_t> thread_tag{0};

  Command apply(const Solved & solved);

 private:
  long seq_ = 0;
};

}  // namespace continue_app

#endif  // REFACTOR_EXAMPLES_CONTINUE_APP_AIMER_PROCESS_HPP
