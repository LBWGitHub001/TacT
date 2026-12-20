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
  CREATE_GLOBAL_BUS(parameter_);
}

void SourceModule::run()
{
  const tact::ParamTable & params = parameter_.value();
  const double amplitude = params.get<double>("source.amplitude");
  const double hertz = params.get<double>("source.hertz");
  const double offset = params.get<double>("source.offset");
  const double dt = std::chrono::duration<double>(this->Trigger::period()).count();
  Sample sample;
  sample.n = n;
  sample.x = offset + amplitude * std::sin(2.0 * kPi * hertz * static_cast<double>(n) * dt);
  ++n;
  this->Port::send<SrcToFilt>(std::move(sample));
}

}  // namespace param_app
