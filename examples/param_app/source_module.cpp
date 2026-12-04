#include "source_module.hpp"

#include <chrono>
#include <cmath>

#include "application.hpp"

namespace param_app
{
namespace
{

constexpr double kPi = 3.141592653589793;

}  // namespace

SourceModule::SourceModule(Application & parent) : Base(parent) {}

void SourceModule::init()
{
  parameter_ = this->GlobalAccess::CreateGlobalBus<SourceParams, SourceCfg>();
}

void SourceModule::run()
{
  const SourceParams & params = parameter_.value();
  const double dt = std::chrono::duration<double>(this->Trigger::period()).count();
  Sample sample;
  sample.n = n;
  sample.x = params.offset +
             params.amplitude * std::sin(2.0 * kPi * params.hertz * static_cast<double>(n) * dt);
  ++n;
  this->Port::send<SrcToFilt>(sample);
}

}  // namespace param_app
