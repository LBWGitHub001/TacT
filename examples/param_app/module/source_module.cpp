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
}

void SourceModule::run()
{
  const tact::ParamTable & params = parameter_.value();
  const auto & amplitude = params.get("source.amplitude");
  const auto & hertz = params.get("source.hertz");
  const auto & offset = params.get("source.offset");
  const double dt = std::chrono::duration<double>(this->Trigger::period()).count();
  Sample sample;
  sample.n = n;
  sample.x = std::get<double>(offset) +
             std::get<double>(amplitude) *
               std::sin(2.0 * kPi * std::get<double>(hertz) * static_cast<double>(n) * dt);
  ++n;
  this->Port::send<SrcToFilt>(std::move(sample));
}

}  // namespace param_app
