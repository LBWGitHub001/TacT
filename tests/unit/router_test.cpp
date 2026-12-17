#include <cstdint>
#include <string>
#include <type_traits>

#include "tact/tact.hpp"
#include "gtest/gtest.h"

namespace
{

struct FanCtrl
{};
struct SelCtrl
{};
struct Cam
{};
struct ToA
{};
struct ToB
{};
struct InA
{};
struct InB
{};
struct Picked
{};

struct Frame
{
  int id = 0;
};

struct Host : tact::Application<>
{};

struct Ctrl : tact::Module<
                Host,
                tact::SelfTrigger,
                tact::OutPort<tact::FanoutControl, FanCtrl>,
                tact::OutPort<tact::SelectorControl, SelCtrl>>
{
  using Module::Module;
  std::uint64_t mask = ~std::uint64_t{0};
  std::size_t index = 0;
  void run() override
  {
    this->Port::template send<FanCtrl>(tact::FanoutControl{mask});
    this->Port::template send<SelCtrl>(tact::SelectorControl{index});
  }
};

struct CamSrc : tact::Module<Host, tact::SelfTrigger, tact::OutPort<Frame, Cam>>
{
  using Module::Module;
  int id = 0;
  void run() override { this->Port::template send<Cam>(Frame{id}); }
};

struct SrcA : tact::Module<Host, tact::SelfTrigger, tact::OutPort<Frame, InA>>
{
  using Module::Module;
  int id = 7;
  void run() override { this->Port::template send<InA>(Frame{id}); }
};

struct SrcB : tact::Module<Host, tact::SelfTrigger, tact::OutPort<Frame, InB>>
{
  using Module::Module;
  int id = 8;
  void run() override { this->Port::template send<InB>(Frame{id}); }
};

using Fan = tact::DataFanout<Host, Frame, Cam, FanCtrl, ToA, ToB>;
using Sel = tact::DataSelector<Host, Frame, Picked, SelCtrl, InA, InB>;

struct SinkA : tact::Module<Host, tact::SelfTrigger, tact::InPort<Frame, ToA>>
{
  using Module::Module;
  int count = 0;
  int last = -1;
  void run() override
  {
    const Frame * f = this->Port::template get<ToA>();
    if (f == nullptr || f->id == last) {
      return;
    }
    last = f->id;
    ++count;
  }
};

struct SinkB : tact::Module<Host, tact::SelfTrigger, tact::InPort<Frame, ToB>>
{
  using Module::Module;
  int count = 0;
  int last = -1;
  void run() override
  {
    const Frame * f = this->Port::template get<ToB>();
    if (f == nullptr || f->id == last) {
      return;
    }
    last = f->id;
    ++count;
  }
};

struct SinkP : tact::Module<Host, tact::SelfTrigger, tact::InPort<Frame, Picked>>
{
  using Module::Module;
  int count = 0;
  int last = -1;
  void run() override
  {
    const Frame * f = this->Port::template get<Picked>();
    if (f == nullptr || f->id == last) {
      return;
    }
    last = f->id;
    ++count;
  }
};

TEST(Router, LayerAndNoThread)
{
  static_assert(std::is_same_v<typename Fan::LayerType, tact::layer::Router>, "");
  static_assert(std::is_same_v<typename Sel::LayerType, tact::layer::Router>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, Fan>, "");
  static_assert(!std::is_base_of_v<tact::enable_thread, Sel>, "");
  static_assert(!std::is_base_of_v<tact::thread_capability, Fan>, "");
}

TEST(Router, FanoutDefaultAllAndMask)
{
  Host app;
  Ctrl ctrl(app);
  tact::InPort<tact::SelectorControl, SelCtrl> unused_selector;
  unused_selector.bind(app);
  CamSrc cam(app);
  Fan fan(app);
  SinkA a(app);
  SinkB b(app);

  cam.id = 3;
  app.init();
  app.spin_once();
  EXPECT_EQ(a.count, 1);
  EXPECT_EQ(b.count, 1);
  EXPECT_EQ(a.last, 3);
  EXPECT_EQ(b.last, 3);

  ctrl.mask = 1ull << 1;
  cam.id = 4;
  app.init();
  app.spin_once();
  EXPECT_EQ(a.count, 1);
  EXPECT_EQ(b.count, 2);
  EXPECT_EQ(b.last, 4);
}

TEST(Router, SelectorDefaultZeroAndIndex)
{
  Host app;
  Ctrl ctrl(app);
  tact::InPort<tact::FanoutControl, FanCtrl> unused_fanout;
  unused_fanout.bind(app);
  SrcA sa(app);
  SrcB sb(app);
  Sel sel(app);
  SinkP p(app);

  app.init();
  app.spin_once();
  EXPECT_EQ(p.count, 1);
  EXPECT_EQ(p.last, 7);

  ctrl.index = 1;
  app.init();
  app.spin_once();
  EXPECT_EQ(p.count, 2);
  EXPECT_EQ(p.last, 8);
}

TEST(Router, SelectorOutOfRangeSendsNothing)
{
  Host app;
  Ctrl ctrl(app);
  tact::InPort<tact::FanoutControl, FanCtrl> unused_fanout;
  unused_fanout.bind(app);
  SrcA sa(app);
  SrcB sb(app);
  Sel sel(app);
  SinkP p(app);

  ctrl.index = 9;
  app.init();
  app.spin_once();
  EXPECT_EQ(p.count, 0);
}

TEST(Router, EmptyControlSlotDefaults)
{
  Host app;
  // 控制线已接好，但未发布控制值，验证两个路由器的默认行为。
  tact::OutPort<tact::FanoutControl, FanCtrl> fan_control;
  tact::OutPort<tact::SelectorControl, SelCtrl> selector_control;
  fan_control.bind(app);
  selector_control.bind(app);
  CamSrc cam(app);
  SrcA sa(app);
  SrcB sb(app);
  Fan fan(app);
  Sel sel(app);
  SinkA a(app);
  SinkB b(app);
  SinkP p(app);

  cam.id = 1;
  app.init();
  app.spin_once();
  EXPECT_EQ(a.count, 1);
  EXPECT_EQ(b.count, 1);
  EXPECT_EQ(p.last, 7);
}

TEST(Router, ViewHasRouterNotThread)
{
  Host app;
  Ctrl ctrl(app);
  CamSrc cam(app);
  Fan fan(app);
  SinkA a(app);
  SinkB b(app);
  const std::string view = app.struct_for_view();
  EXPECT_NE(view.find("\"layer\": \"Router\""), std::string::npos);
  EXPECT_EQ(view.find("\"layer\": \"Initial\""), std::string::npos);
}

}  // namespace
