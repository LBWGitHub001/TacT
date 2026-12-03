#include "generate_module.hpp"

#include <cmath>

#include "application.hpp"

namespace port_line
{
namespace
{

constexpr float kPi = 3.14159265f;
constexpr float kHertz = 5.0f;

}  // namespace

GenerateModule::GenerateModule(Application & parent) : Base(parent)
{
  this->set_period(std::chrono::milliseconds{20});
}

void GenerateModule::run()
{
  const float dt = std::chrono::duration<float>(this->period()).count();
  Sample sample;
  sample.n = n_;
  sample.x = std::sin(2.0f * kPi * kHertz * static_cast<float>(n_) * dt);
  ++n_;
  this->send<GenToLpf>(sample);
}

}  // namespace port_line
