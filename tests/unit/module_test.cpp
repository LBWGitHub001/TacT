#include "tact/component/module.hpp"
#include "tact/trigger/input_trigger.hpp"
#include "gtest/gtest.h"

namespace
{

struct AtoB {};
struct Payload
{
  int v = 0;
};

struct FakeApp : tact::Application<>
{};

struct Src : tact::Module<FakeApp, tact::SelfTrigger, tact::TypedOutPort<Payload, AtoB>>
{
  using Module::Module;
  void run() { send<AtoB>(Payload{4}); }
};

struct Dst : tact::Module<FakeApp, tact::InputTrigger<AtoB>, tact::TypedInPort<Payload, AtoB>>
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
  struct Reset : tact::Module<FakeApp, tact::Signal>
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
