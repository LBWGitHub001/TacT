#include "aimer_process.hpp"

#include "detector_module.hpp"

namespace continue_app
{

AimerProcess::AimerProcess(DetectorModule & parent) : Process(parent) {}

Command AimerProcess::apply(const Solved & solved)
{
  thread_tag.store(this_thread_tag());
  runs.fetch_add(1);

  Command cmd{};
  cmd.frame_id = solved.frame_id;
  cmd.control = solved.valid;
  if (solved.valid) {
    cmd.yaw = solved.yaw;
    cmd.pitch = solved.pitch + 0.01 * solved.distance;
  }
  cmd.seq = ++seq_;
  last_sent_frame.store(solved.frame_id);
  return cmd;
}

}  // namespace continue_app
