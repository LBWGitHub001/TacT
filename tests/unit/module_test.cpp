#include "framework/module/module.hpp"
#include "gtest/gtest.h"

namespace
{

struct AtoB {};
struct Payload
{
  int v = 0;
};

struct FakeApp : ckyf::Application<>
{};

struct Src : ckyf::Module<FakeApp, ckyf::SelfTrigger, ckyf::OutPort<Payload, AtoB>>
{
  using Module::Module;
  void run() { send<AtoB>(Payload{4}); }
};

struct Dst : ckyf::Module<FakeApp, ckyf::InputTrigger, ckyf::InPort<Payload, AtoB>>
{
  using Module::Module;
  void run() {}
};

TEST(Module, SendReachesGet)
{
  FakeApp app;
  Src src(app);
  Dst dst(app);
  src.run();
  ASSERT_NE(dst.get<AtoB>(), nullptr);
  EXPECT_EQ(dst.get<AtoB>()->v, 4);
}

TEST(Module, SignalNotify)
{
  struct Reset : ckyf::Module<FakeApp, ckyf::SignalTrigger>
  {
    using Module::Module;
    void run() {}
  };
  FakeApp app;
  Reset reset(app);
  EXPECT_FALSE(reset.notified());
  reset.notify();
  EXPECT_TRUE(reset.notified());
}

}  // namespace
