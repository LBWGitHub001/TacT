#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>

#include "tact/tact.hpp"
#include "gtest/gtest.h"

namespace
{

struct Cam
{};
struct ToA
{};
struct ToB
{};
struct FanCtrl
{};
struct In0
{};
struct In1
{};
struct Picked
{};
struct SelCtrl
{};
struct MoveTopic
{};

struct BigImage
{
  static constexpr int kW = 1920;
  static constexpr int kH = 1080;
  static constexpr int kC = 3;
  static constexpr std::size_t kBytes = static_cast<std::size_t>(kW) * kH * kC;

  static std::atomic<int> copies;

  std::unique_ptr<std::byte[]> pixels;
  int id = 0;

  BigImage() : pixels(std::make_unique<std::byte[]>(kBytes)) {}

  BigImage(const BigImage & other) : pixels(std::make_unique<std::byte[]>(kBytes)), id(other.id)
  {
    copies.fetch_add(1, std::memory_order_relaxed);
    if (other.pixels) {
      std::memcpy(pixels.get(), other.pixels.get(), kBytes);
    }
  }

  BigImage(BigImage && other) noexcept : pixels(std::move(other.pixels)), id(other.id) {}

  BigImage & operator=(const BigImage &) = delete;
  BigImage & operator=(BigImage &&) = delete;
};

std::atomic<int> BigImage::copies{0};

struct MoveOnly
{
  std::unique_ptr<int> n;
  explicit MoveOnly(int v) : n(std::make_unique<int>(v)) {}
  MoveOnly(const MoveOnly &) = delete;
  MoveOnly & operator=(const MoveOnly &) = delete;
  MoveOnly(MoveOnly &&) = default;
  MoveOnly & operator=(MoveOnly &&) = default;
};

struct Host : tact::Application<>
{};

struct CamSrc : tact::Module<Host, tact::SelfTrigger, tact::OutPort<BigImage, "Cam">>
{
  using Module::Module;
};

struct FanCtrlSrc : tact::Module<Host, tact::SelfTrigger, tact::OutPort<tact::FanoutControl, "FanCtrl">>
{
  using Module::Module;
};

using Fan = tact::DataFanout<Host, BigImage, "Cam", "FanCtrl", "ToA", "ToB">;

struct SinkA : tact::Module<Host, tact::SelfTrigger, tact::InPort<BigImage, "ToA">>
{
  using Module::Module;
};

struct SinkB : tact::Module<Host, tact::SelfTrigger, tact::InPort<BigImage, "ToB">>
{
  using Module::Module;
};

struct DirectIn : tact::Module<Host, tact::SelfTrigger, tact::InPort<BigImage, "Cam">>
{
  using Module::Module;
};

struct Src0 : tact::Module<Host, tact::SelfTrigger, tact::OutPort<BigImage, "In0">>
{
  using Module::Module;
};

struct Src1 : tact::Module<Host, tact::SelfTrigger, tact::OutPort<BigImage, "In1">>
{
  using Module::Module;
};

struct SelCtrlSrc
  : tact::Module<Host, tact::SelfTrigger, tact::OutPort<tact::SelectorControl, "SelCtrl">>
{
  using Module::Module;
};

using Sel = tact::DataSelector<Host, BigImage, "Picked", "SelCtrl", "In0", "In1">;

struct SinkP : tact::Module<Host, tact::SelfTrigger, tact::InPort<BigImage, "Picked">>
{
  using Module::Module;
};

struct MoveOut : tact::Module<Host, tact::SelfTrigger, tact::TypedOutPort<MoveOnly, MoveTopic>>
{
  using Module::Module;
};

struct MoveIn : tact::Module<Host, tact::SelfTrigger, tact::TypedInPort<MoveOnly, MoveTopic>>
{
  using Module::Module;
};

BigImage make_image(int id)
{
  BigImage img;
  img.id = id;
  std::memset(img.pixels.get(), static_cast<int>(id & 0xff), BigImage::kBytes);
  return img;
}

TEST(PortZeroCopy, MoveSendKeepsPixelAddress)
{
  BigImage::copies.store(0);
  Host app;
  CamSrc src(app);
  DirectIn in(app);
  app.init();

  BigImage img = make_image(1);
  const std::byte * addr = img.pixels.get();
  src.send<"Cam">(std::move(img));

  const BigImage * got = in.get<"Cam">();
  ASSERT_NE(got, nullptr);
  EXPECT_EQ(got->id, 1);
  EXPECT_EQ(got->pixels.get(), addr);
  EXPECT_EQ(BigImage::copies.load(), 0);
}

TEST(PortZeroCopy, HandleSendKeepsPixelAddress)
{
  BigImage::copies.store(0);
  Host app;
  CamSrc src(app);
  DirectIn in(app);
  app.init();

  BigImage img = make_image(2);
  const std::byte * addr = img.pixels.get();
  src.send<"Cam">(tact::DataHandle<BigImage>(std::move(img)));

  const BigImage * got = in.get<"Cam">();
  ASSERT_NE(got, nullptr);
  EXPECT_EQ(got->pixels.get(), addr);
  EXPECT_EQ(in.handle<"Cam">().get()->pixels.get(), addr);
  EXPECT_EQ(BigImage::copies.load(), 0);
}

TEST(PortZeroCopy, FanoutSharesOneBuffer)
{
  BigImage::copies.store(0);
  Host app;
  CamSrc src(app);
  FanCtrlSrc ctrl(app);
  Fan fan(app);
  SinkA a(app);
  SinkB b(app);
  app.init();

  BigImage img = make_image(3);
  const std::byte * addr = img.pixels.get();
  src.send<"Cam">(std::move(img));
  ctrl.send<"FanCtrl">(tact::FanoutControl{~std::uint64_t{0}});
  fan.run();

  const BigImage * fa = a.get<"ToA">();
  const BigImage * fb = b.get<"ToB">();
  ASSERT_NE(fa, nullptr);
  ASSERT_NE(fb, nullptr);
  EXPECT_EQ(fa->pixels.get(), addr);
  EXPECT_EQ(fb->pixels.get(), addr);
  EXPECT_EQ(fa->pixels.get(), fb->pixels.get());
  EXPECT_EQ(BigImage::copies.load(), 0);
}

TEST(PortZeroCopy, SelectorForwardsChosenBuffer)
{
  BigImage::copies.store(0);
  Host app;
  Src0 s0(app);
  Src1 s1(app);
  SelCtrlSrc ctrl(app);
  Sel sel(app);
  SinkP p(app);
  app.init();

  BigImage img0 = make_image(10);
  BigImage img1 = make_image(11);
  const std::byte * addr0 = img0.pixels.get();
  const std::byte * addr1 = img1.pixels.get();
  s0.send<"In0">(std::move(img0));
  s1.send<"In1">(std::move(img1));
  ctrl.send<"SelCtrl">(tact::SelectorControl{1});
  sel.run();

  const BigImage * got = p.get<"Picked">();
  ASSERT_NE(got, nullptr);
  EXPECT_EQ(got->id, 11);
  EXPECT_EQ(got->pixels.get(), addr1);
  EXPECT_NE(got->pixels.get(), addr0);
  EXPECT_EQ(BigImage::copies.load(), 0);
}

TEST(PortZeroCopy, MoveOnlySendAndHandle)
{
  Host app;
  MoveOut out(app);
  MoveIn in(app);
  app.init();

  MoveOnly a(4);
  out.send<MoveTopic>(std::move(a));
  ASSERT_NE(in.get<MoveTopic>(), nullptr);
  EXPECT_EQ(*in.get<MoveTopic>()->n, 4);

  MoveOnly b(5);
  out.send<MoveTopic>(tact::DataHandle<MoveOnly>(std::move(b)));
  ASSERT_NE(in.get<MoveTopic>(), nullptr);
  EXPECT_EQ(*in.get<MoveTopic>()->n, 5);
}

TEST(PortZeroCopy, LvalueSendCopiesAndChangesAddress)
{
  BigImage::copies.store(0);
  Host app;
  CamSrc src(app);
  DirectIn in(app);
  app.init();

  BigImage img = make_image(9);
  const std::byte * addr = img.pixels.get();
  // 左值 send 走 deprecated 重载：会拷 T。不要 compile_fail。
  // 直接打 OutPort，避免 warning 记在 enable_port.hpp 的实例化点上。
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  static_cast<tact::OutPort<BigImage, "Cam"> &>(src).send(img);
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

  const BigImage * got = in.get<"Cam">();
  ASSERT_NE(got, nullptr);
  EXPECT_GE(BigImage::copies.load(), 1);
  EXPECT_NE(got->pixels.get(), addr);
  EXPECT_EQ(img.pixels.get(), addr);
}

}  // namespace
