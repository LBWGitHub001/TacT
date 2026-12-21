#include <atomic>
#include <thread>

#include "gtest/gtest.h"
#include "tact/tact.hpp"

namespace {
struct Topic {};
struct App : tact::Application<> {};

TEST(Concurrency, SharedInputHandles) {
  App app;
  tact::TypedOutPort<int, Topic> out;
  tact::TypedInPort<int, Topic> in;
  out.bind(app);
  in.bind(app);
  out.send(0);
  std::atomic<bool> failed{false};
  auto read = [&] {
    int previous = 0;
    for (int i = 0; i < 10000; ++i) {
      const auto sample = in.handle();
      if (!sample || *sample < previous) {
        failed = true;
        return;
      }
      previous = *sample;
    }
  };
  std::thread first(read);
  std::thread second(read);
  for (int i = 1; i <= 10000; ++i) out.send(int{i});
  first.join();
  second.join();
  EXPECT_FALSE(failed);
}

TEST(Concurrency, InputPointerSurvivesOtherReader) {
  App app;
  tact::TypedOutPort<int, Topic> out;
  tact::TypedInPort<int, Topic> in;
  out.bind(app);
  in.bind(app);
  out.send(1);
  const int* saved = in.get();
  ASSERT_NE(saved, nullptr);
  // 另一线程先覆盖槽，再读取新值，确保旧槽和读缓存都经历替换。
  std::thread writer([&] {
    out.send(2);
    EXPECT_EQ(*in.get(), 2);
  });
  writer.join();
  EXPECT_EQ(*saved, 1);
}

TEST(Concurrency, GlobalReadSurvivesOverwriteAndEviction) {
  tact::GlobalMemory<int, Topic> memory{1};
  memory.put(tact::Timestamp{1}, 1);
  const int* saved = memory.latest();
  ASSERT_NE(saved, nullptr);
  std::thread writer([&] {
    memory.put(tact::Timestamp{1}, 2);
    EXPECT_EQ(memory.value(), 2);
    memory.put(tact::Timestamp{2}, 3);
  });
  writer.join();
  EXPECT_EQ(*saved, 1);
  EXPECT_EQ(memory.value(), 3);
}

struct Source : tact::Device<App, tact::TypedOutPort<int, Topic>> {
  using Device::Device;
  std::atomic<int> stops{0};

  /// 模拟设备停机回调，重复进入可能导致同一 SDK 线程被重复 join。
  void request_stop() override {
    ++stops;
    tact::IPlugin::request_stop();
  }
};

struct Sink
    : tact::Module<App, tact::InputTrigger<Topic>, tact::TypedInPort<int, Topic>> {
  using Module::Module;
  void run() override { ADD_FAILURE() << "空输入不应触发计算"; }
};

TEST(Concurrency, StopBeforeOrDuringInputWait) {
  for (int i = 0; i < 100; ++i) {
    App app;
    Source source(app);
    Sink sink(app);
    app.init();
    std::thread spinner([&] { app.spin(); });
    if (i % 2) std::this_thread::yield();
    app.request_stop();
    spinner.join();
    ASSERT_EQ(source.stops.load(), 1);
  }
}

TEST(Concurrency, GlobalReadersObserveMonotonicSnapshots) {
  tact::GlobalMemory<int, Topic> memory{1};
  memory.put(tact::Timestamp{0}, 0);
  std::atomic<bool> failed{false};
  auto read = [&] {
    int previous = 0;
    for (int i = 0; i < 10000; ++i) {
      const int& value = memory.value();
      if (i % 64 == 0) std::this_thread::yield();
      if (value < previous) failed = true;
      previous = value;
    }
  };
  std::thread first(read);
  std::thread second(read);
  for (int i = 1; i <= 10000; ++i) memory.put(tact::Timestamp{i / 2}, i);
  first.join();
  second.join();
  EXPECT_FALSE(failed);
  EXPECT_EQ(memory.value(), 10000);
}

TEST(Concurrency, ConcurrentStopInvokesDeviceOnce) {
  for (int i = 0; i < 50; ++i) {
    App app;
    Source source(app);
    Sink sink(app);
    app.init();
    std::thread spinner([&] { app.spin(); });
    std::thread other([&] { app.request_stop(); });
    app.request_stop();
    other.join();
    spinner.join();
    ASSERT_EQ(source.stops.load(), 1);
  }
}

TEST(Concurrency, ReliableSenderStopsBeforePortDestruction) {
  for (int i = 0; i < 100; ++i) {
    App app;
    tact::TypedResponsePort<int, Topic> out;
    tact::TypedRequestPort<int, Topic> in;
    out.bind(app);
    in.bind(app);
    std::thread sender([&] { out.deliver(42); });
    // 确认已经进入待确认状态，避免只覆盖停机早于发送的路径。
    in.wait_until(0);
    in.stop_wait();
    sender.join();
    EXPECT_EQ(in.generation(), 1u);
  }
}
}  // namespace
