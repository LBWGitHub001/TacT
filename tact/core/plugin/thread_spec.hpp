#ifndef TACT_CORE_PLUGIN_THREAD_SPEC_HPP
#define TACT_CORE_PLUGIN_THREAD_SPEC_HPP

#include <cstdio>
#include <string>

#if defined(__linux__)
#include <cerrno>
#include <cstring>
#include <pthread.h>
#include <sched.h>
#endif

namespace tact
{

/// 框架工作线程调度策略。
enum class ThreadPolicy
{
  Normal,
  Fifo,
  RoundRobin
};

/// 框架工作线程属性配置（在 `Application::spin()` 启动工作线程后生效）。
struct ThreadSpec
{
  std::string name;
  int cpu_core = -1;
  ThreadPolicy policy = ThreadPolicy::Normal;
  int priority = 0;
};

/// 在当前线程应用 ThreadSpec。权限不足等非致命失败仅向 stderr 输出告警并降级继续运行。
inline void apply_thread_spec(const ThreadSpec & spec)
{
#if defined(__linux__)
  const pthread_t self = pthread_self();
  if (!spec.name.empty()) {
    const std::string truncated = spec.name.substr(0, 15);
    const int rc = pthread_setname_np(self, truncated.c_str());
    if (rc != 0) {
      std::fprintf(
        stderr, "[tact] pthread_setname_np('%s') 失败: %s\n",
        truncated.c_str(), std::strerror(rc));
    }
  }
  if (spec.cpu_core >= 0) {
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(static_cast<unsigned>(spec.cpu_core), &set);
    const int rc = pthread_setaffinity_np(self, sizeof(set), &set);
    if (rc != 0) {
      std::fprintf(
        stderr, "[tact] pthread_setaffinity_np(core=%d) 失败: %s\n",
        spec.cpu_core, std::strerror(rc));
    }
  }
  if (spec.policy != ThreadPolicy::Normal) {
    const int sched_policy =
      spec.policy == ThreadPolicy::Fifo ? SCHED_FIFO : SCHED_RR;
    sched_param param{};
    param.sched_priority = spec.priority;
    const int rc = pthread_setschedparam(self, sched_policy, &param);
    if (rc != 0) {
      std::fprintf(
        stderr, "[tact] pthread_setschedparam(policy=%d, prio=%d) 失败: %s（已降级）\n",
        sched_policy, spec.priority, std::strerror(rc));
    }
  }
#else
  (void)spec;
#endif
}

}  // namespace tact

#endif  // TACT_CORE_PLUGIN_THREAD_SPEC_HPP
