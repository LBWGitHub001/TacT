#include "application.hpp"
#include "module/detector_module.hpp"
#include "tact/core/data/data_handle.hpp"
#include "tact/core/data/timestamp.hpp"
#include "tact/component/module.hpp"
#include "tact/component/process.hpp"
#include "tact/memory/memory.hpp"
#include "gtest/gtest.h"

namespace
{

struct Host : tact::Application<>
{};

struct Mod : tact::Module<Host, tact::SelfTrigger>
{
  using Module::Module;
};

struct Stg : tact::Process<Mod>
{
  using Process::Process;
};

struct ConstAlgo : min_app::IAlgorithm
{
  int value = 0;

  explicit ConstAlgo(int v) : value(v) {}

  min_app::DetectionList apply(
    const min_app::ImageFrame & image,
    const min_app::Transform & tf,
    const min_app::FsmState * fsm) override
  {
    (void)image;
    (void)tf;
    (void)fsm;
    min_app::DetectionList out{};
    out.count = value;
    return out;
  }
};

TEST(StageAlgo, ProcessBusSameObjectAsModule)
{
  Host app;
  Mod mod(app);
  Stg stage(mod);
  auto & g1 = mod.CreateGlobalBus<int, tact::Topic<"GimbalPose">>();
  auto & g2 = stage.CreateGlobalBus<int, tact::Topic<"GimbalPose">>();
  EXPECT_EQ(&g1, &g2);
  g1.put(tact::Timestamp{1}, tact::DataHandle<int>(4));
  EXPECT_EQ(*g2.at(tact::Timestamp{1})->get(), 4);

  auto & l1 = mod.CreateLocalBus<int, tact::Topic<"DetectionState">>();
  auto & l2 = stage.CreateLocalBus<int, tact::Topic<"DetectionState">>();
  EXPECT_EQ(&l1, &l2);
  l1.put(tact::DataHandle<int>(8));
  EXPECT_EQ(*l2.get(), 8);
}

TEST(StageAlgo, DetectorProcessSharesModuleLocal)
{
  min_app::Application app;
  app.init();
  EXPECT_EQ(app.detector.fsm, app.detector.detect.process.fsm);
  auto & from_stage =
      app.detector.detect.CreateLocalBus<min_app::FsmState, tact::Topic<"DetectionState">>();
  EXPECT_EQ(app.detector.fsm, &from_stage);
  auto & g_mod = app.detector.CreateGlobalBus<min_app::Transform, tact::Topic<"GimbalPose">>();
  auto & g_stg =
      app.detector.detect.CreateGlobalBus<min_app::Transform, tact::Topic<"GimbalPose">>();
  EXPECT_EQ(&g_mod, &g_stg);
}

TEST(StageAlgo, SwapAlgorithmChangesProcessOutput)
{
  Host app;
  Mod mod(app);
  auto & fsm = mod.CreateLocalBus<min_app::FsmState, tact::Topic<"DetectionState">>();
  ConstAlgo first(1);
  ConstAlgo second(99);
  min_app::DetectWork p1{&fsm, first};
  min_app::DetectWork p2{&fsm, second};
  min_app::ImageFrame image{0};
  min_app::Transform tf{};
  EXPECT_EQ(p1.apply(image, tf).count, 1);
  EXPECT_EQ(p2.apply(image, tf).count, 99);
}

}  // namespace
