#ifndef TACT_EXAMPLES_LEARN_LAB_G_STEREO_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_LAB_G_STEREO_APPLICATION_HPP

#include <iostream>
#include "tact/tact.hpp"

namespace learn_lab_g_stereo
{
using Host = tact::Application<>;

struct LeftCamera : tact::Device<Host, tact::OutPort<int, "LeftFrame">>
{
  using Device::Device;
  void on_frame(int frame) { send<"LeftFrame">(int{frame}); }
};

struct RightCamera : tact::Device<Host, tact::OutPort<int, "RightFrame">>
{
  using Device::Device;
  void on_frame(int frame) { send<"RightFrame">(int{frame}); }
};

struct Stereo : tact::Module<Host, tact::Signal, tact::InPort<int, "LeftFrame">,
                             tact::InPort<int, "RightFrame">>
{
  using Module::Module;
  int paired = -1;
  int pairs = 0;
  int mismatches = 0;
  int limit = 6;
  bool valid = true;
  void run() override
  {
    const auto * left = get<"LeftFrame">();
    const auto * right = get<"RightFrame">();
    if (left && right && *left == *right)
    {
      paired = *left;
      std::cout << "paired=" << paired << std::endl;
      valid &= paired == 42 + pairs;
    }
    else
    {
      ++mismatches;
      std::cout << "mismatch left=" << (left ? *left : -1) << " right=" << (right ? *right : -1)
                << std::endl;
    }
    if (++pairs >= limit) this->parent().request_stop();
  }
};

struct StereoSource : tact::Module<Host, tact::Timer<150>, tact::Depends<LeftCamera, RightCamera, Stereo>>
{
  using Module::Module;
  int frame = 42;
  bool drop = false;
  bool swap = false;
  void run() override
  {
    int left = frame;
    int right = swap ? frame + 1 : frame;
    if (!(drop && frame == 43))
    {
      getComponent<LeftCamera>().on_frame(left);
      getComponent<RightCamera>().on_frame(right);
    }
    else
    {
      getComponent<LeftCamera>().on_frame(left);
    }
    getComponent<Stereo>().notify();
    ++frame;
  }
};

using Application = tact::Application<LeftCamera, RightCamera, Stereo, StereoSource>;
}  // namespace learn_lab_g_stereo
#endif
