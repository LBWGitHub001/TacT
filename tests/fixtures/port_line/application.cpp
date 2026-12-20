#include "application.hpp"

namespace port_line
{

Application::Application() : generate(*this), lowpass(*this), convolve(*this) {}

}  // namespace port_line
