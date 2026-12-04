#include "application.hpp"

namespace continue_app
{

Application::Application() : camera(*this), detector(*this), sink(*this) {}

}  // namespace continue_app
