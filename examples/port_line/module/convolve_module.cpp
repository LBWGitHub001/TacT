#include "convolve_module.hpp"

#include <cstdio>

#include "application.hpp"

namespace port_line
{

ConvolveModule::ConvolveModule(Application & parent) : Base(parent) {}

void ConvolveModule::run()
{
  const Sample * in = this->Port::get<tact::Topic<"LowPassSample">>();
  if (in == nullptr) {
    return;
  }
  delay_[head_] = in->x;
  head_ = (head_ + 1) % kTap;
  float y = 0;
  // kernel_[0] 乘最旧样点，与 delay_ 环形缓冲对齐。
  for (std::size_t i = 0; i < kTap; ++i) {
    const std::size_t idx = (head_ + i) % kTap;
    y += kernel_[i] * delay_[idx];
  }
  last = y;
  ++count;
  std::printf("n=%d y=%.4f\n", in->n, y);
}

}  // namespace port_line
