#include "source_module.hpp"

#include <chrono>
#include <cmath>
#include <variant>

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
  const tact::ParamTable & params = parameter_.value();
  amplitude_ = &params.get("source.amplitude");
  hertz_ = &params.get("source.hertz");
  offset_ = &params.get("source.offset");
}

void SourceModule::run()
{
  const double dt = std::chrono::duration<double>(this->Trigger::period()).count();
  Sample sample;
  sample.n = n;
  sample.x = std::get<double>(*offset_) +
             std::get<double>(*amplitude_) *
               std::sin(2.0 * kPi * std::get<double>(*hertz_) * static_cast<double>(n) * dt);
  ++n;
  this->Port::send<tact::Topic<"RawSample">>(std::move(sample));
}

}  // namespace param_app
