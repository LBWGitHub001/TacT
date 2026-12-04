#include "application.hpp"

namespace device_app
{

Application::Application() : camera(*this), sink(*this) {}

}  // namespace device_app
