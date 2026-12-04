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

SourceModule::SourceModule(Application & parent)
    : Base(parent),
      amplitude(this->GlobalAccess::Param<double>("source.amplitude")),
      hertz(this->GlobalAccess::Param<double>("source.hertz")),
      offset(this->GlobalAccess::ParamOr<double>("source.offset", 0.0))
{}

void SourceModule::run()
{
  const double dt = std::chrono::duration<double>(this->Trigger::period()).count();
  Sample sample;
  sample.n = n;
  sample.x = offset + amplitude * std::sin(2.0 * kPi * hertz * static_cast<double>(n) * dt);
  ++n;
  this->Port::send<SrcToFilt>(sample);
}

}  // namespace param_app
