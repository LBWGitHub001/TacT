#include "lowpass_module.hpp"

#include "application.hpp"

namespace port_line
{

LowPassModule::LowPassModule(Application & parent) : Base(parent) {}

void LowPassModule::run()
{
  const Sample * in = this->Port::get<tact::Topic<"GenToLpf">>();
  if (in == nullptr) {
    return;
  }
  y_ = alpha_ * in->x + (1.0f - alpha_) * y_;
  this->Port::send<tact::Topic<"LpfToConv">>(Sample{in->n, y_});
}

}  // namespace port_line
