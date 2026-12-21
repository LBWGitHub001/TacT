#include <atomic>
#include <chrono>
#include <thread>

#include "tact/component/module.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "tact/trigger/impl/task_loop.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicLoop {};

struct FakeApp : tact::Application<>
{};

struct Src : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedOutPort<int, TopicLoop>>
{
  using Module::Module;
};

struct Dst : tact::Module<FakeApp, tact::InputTrigger<TopicLoop>, tact::TypedInPort<int, TopicLoop>>
{
  using Module::Module;

  std::atomic<int> runs{0};
  std::atomic<int> last{-1};

  void run()
  {
    const int * v = get<TopicLoop>();
    if (v == nullptr) {
      return;
    }
    last.store(*v);
    runs.fetch_add(1);
  }
};

TEST(TaskLoop, InputModuleSeesLatestAndStops)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  app.init();
  tact::TaskLoop<Dst> loop(dst);
  loop.start();

  constexpr int kSends = 5;
  for (int i = 0; i < kSends; ++i) {
    src.send<TopicLoop>(int{i});
  }

  const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);
  while (dst.last.load() != kSends - 1 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }

  loop.request_stop();
  loop.join();

  EXPECT_GE(dst.runs.load(), 1);
  EXPECT_EQ(dst.last.load(), kSends - 1);
}

}  // namespace
