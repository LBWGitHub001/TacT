#include "tact/tact.hpp"
#include "gtest/gtest.h"

namespace
{

using Host = tact::Application<>;

struct Camera : tact::Module<Host, tact::Timer<1>, tact::OutPort<int, "RawFrame">>
{
  using Module::Module;
  int frame = 0;
  void run() override { send<"RawFrame">(++frame); }
};

struct Detector : tact::Module<
                    Host, tact::Listen<"RawFrame">, tact::InPort<int, "RawFrame">,
                    tact::OutPort<bool, "Target">>
{
  using Module::Module;
  tact::LocalRW<int, "Count"> count;

  void init() override { InitBus(count); }

  void run() override
  {
    const auto * frame = get<"RawFrame">();
    if (frame == nullptr) {
      return;
    }
    count.put(count.get_or(0) + 1);
    send<"Target">(*frame > 0);
  }
};

struct Controller : tact::Module<Host, tact::Listen<"Target">, tact::InPort<bool, "Target">>
{
  using Module::Module;
  int received = 0;
  void run() override
  {
    if (get<"Target">() != nullptr) {
      ++received;
      if (received == 20) {
        this->parent().request_stop();
      }
    }
  }
};

struct Application : Host
{
  Camera camera{*this};
  Detector detector{*this};
  Controller controller{*this};
};

static_assert(tact::check_application<Camera, Detector, Controller>());

}  // namespace

TEST(Version, PublicConstants)
{
  EXPECT_EQ(tact::version::major, 2);
  EXPECT_EQ(tact::version::minor, 1);
  EXPECT_EQ(tact::version::patch, 0);
  EXPECT_STREQ(tact::version::string, "2.1.0");
  EXPECT_TRUE(tact::version::at_least(2, 1, 0));
  EXPECT_TRUE(tact::version::at_least(2, 0, 0));
  EXPECT_FALSE(tact::version::at_least(2, 1, 1));
}

TEST(ApiV2, LiteralTopicListenAndLocalBus)
{
  Application app;
  app.init();
  app.spin();
  EXPECT_EQ(app.controller.received, 20);
  EXPECT_GE(app.detector.count.get_or(0), 20);
}

TEST(ApiV2, HandleIsZeroCopy)
{
  Application app;
  app.init();
  app.camera.send<"RawFrame">(9);
  const int * first = app.detector.get<"RawFrame">();
  auto handle = app.detector.handle<"RawFrame">();
  ASSERT_NE(first, nullptr);
  ASSERT_TRUE(static_cast<bool>(handle));
  EXPECT_EQ(handle.get(), first);
}
