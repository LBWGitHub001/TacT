#ifndef TACT_EXAMPLES_LEARN_03_WAKEUP_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_03_WAKEUP_APPLICATION_HPP

#include <atomic>
#include <iostream>
#include <mutex>
#include <thread>

#include "tact/tact.hpp"

namespace learn_03_wakeup
{
using Host = tact::Application<>;

struct Frame
{
  int id;
};

/// 两组共用的观测探针。只用于实验记录，不是业务状态。
struct Probe
{
  std::atomic<int> phase{0};
  std::atomic<int> published{0};
  std::atomic<int> detector_runs{0};
  std::atomic<int> distinct{0};
  std::atomic<int> runs_pause_enter{0};
  std::atomic<int> runs_pause_exit{0};
  std::atomic<int> distinct_pause_enter{0};
  std::atomic<int> distinct_pause_exit{0};
  std::mutex mu;
  int last_id = -1;
};

inline Probe probe;

inline void reset_probe()
{
  probe.phase = 0;
  probe.published = 0;
  probe.detector_runs = 0;
  probe.distinct = 0;
  probe.runs_pause_enter = 0;
  probe.runs_pause_exit = 0;
  probe.distinct_pause_enter = 0;
  probe.distinct_pause_exit = 0;
  std::lock_guard<std::mutex> lock(probe.mu);
  probe.last_id = -1;
}

/// 每 200 ms 发布递增帧号。中间停止发送约一秒，再恢复。停机由 Watchdog 负责。
struct Camera : tact::Module<Host, tact::Timer<200>, tact::OutPort<Frame, "RawFrame">>
{
  using Module::Module;
  const char * group = "A";
  int next = 1;
  int pause_after = 5;
  int drain_ticks = 2;
  int pause_ticks = 5;
  int resume_count = 5;
  int silent = 0;
  enum class Stage
  {
    Publish,
    Drain,
    Pause,
    Resume,
    Idle
  };
  Stage stage = Stage::Publish;
  int sent_before_pause = 0;
  int sent_after_pause = 0;

  void snapshot_pause_enter()
  {
    probe.runs_pause_enter = probe.detector_runs.load();
    probe.distinct_pause_enter = probe.distinct.load();
    probe.phase = 1;
    std::cout << "group=" << group << " role=camera phase=pause published="
              << probe.published.load() << std::endl;
  }

  void snapshot_pause_exit()
  {
    probe.runs_pause_exit = probe.detector_runs.load();
    probe.distinct_pause_exit = probe.distinct.load();
    probe.phase = 2;
    std::cout << "group=" << group << " role=camera phase=resume" << std::endl;
  }

  void run() override
  {
    switch (stage)
    {
    case Stage::Publish:
      send<"RawFrame">(Frame{next});
      ++probe.published;
      std::cout << "group=" << group << " role=camera phase=publish id=" << next
                << " thread=" << std::this_thread::get_id() << std::endl;
      ++next;
      if (++sent_before_pause >= pause_after) stage = Stage::Drain;
      break;
    case Stage::Drain:
      if (++silent >= drain_ticks)
      {
        silent = 0;
        snapshot_pause_enter();
        stage = Stage::Pause;
      }
      break;
    case Stage::Pause:
      if (++silent >= pause_ticks)
      {
        snapshot_pause_exit();
        stage = Stage::Resume;
      }
      break;
    case Stage::Resume:
      send<"RawFrame">(Frame{next});
      ++probe.published;
      std::cout << "group=" << group << " role=camera phase=publish id=" << next
                << " thread=" << std::this_thread::get_id() << std::endl;
      ++next;
      if (++sent_after_pause >= resume_count) stage = Stage::Idle;
      break;
    case Stage::Idle:
      break;
    }
  }
};

template <typename Trigger>
struct Detector : tact::Module<Host, Trigger, tact::InPort<Frame, "RawFrame">>
{
  using Base = tact::Module<Host, Trigger, tact::InPort<Frame, "RawFrame">>;
  using Base::Base;
  const char * group = "A";
  int last = -1;
  int runs = 0;
  int distinct = 0;

  void run() override
  {
    ++runs;
    ++probe.detector_runs;
    const Frame * frame = this->template get<"RawFrame">();
    int id = -1;
    if (frame)
    {
      id = frame->id;
      if (id != last)
      {
        last = id;
        ++distinct;
        ++probe.distinct;
        std::lock_guard<std::mutex> lock(probe.mu);
        probe.last_id = id;
      }
    }
#if TACT_RUNTIME_STATS
    const auto consume =
        static_cast<const tact::InPort<Frame, "RawFrame"> &>(*this).stats().consume_count.load();
    std::cout << "group=" << group << " role=detector run=" << runs << " last=" << id
              << " distinct=" << distinct << " framework_consume=" << consume
              << " thread=" << std::this_thread::get_id() << std::endl;
#else
    std::cout << "group=" << group << " role=detector run=" << runs << " last=" << id
              << " distinct=" << distinct << " thread=" << std::this_thread::get_id() << std::endl;
#endif
  }
};

using TimerDetector = Detector<tact::Timer<50>>;
using ListenDetector = Detector<tact::Listen<"RawFrame">>;

/// 独立停止条件，不依赖最后一帧抵达。
struct Watchdog : tact::Module<Host, tact::Timer<50>>
{
  using Module::Module;
  int ticks = 0;
  int limit = 200;
  void run() override
  {
    if (++ticks >= limit) this->parent().request_stop();
  }
};

/// 即使相机断流也定期输出健康状态。检测仍只随新帧运行。
struct Health : tact::Module<Host, tact::Timer<200>>
{
  using Module::Module;
  const char * group = "H";
  int reports = 0;
  void run() override
  {
    std::lock_guard<std::mutex> lock(probe.mu);
    ++reports;
    std::cout << "group=" << group << " role=health last_id=" << probe.last_id
              << " reports=" << reports << std::endl;
  }
};

using TimerApp = tact::Application<Camera, TimerDetector, Watchdog>;
using ListenApp = tact::Application<Camera, ListenDetector, Watchdog>;
using HealthApp = tact::Application<Camera, ListenDetector, Health, Watchdog>;
using Application = TimerApp;

}  // namespace learn_03_wakeup

#endif
