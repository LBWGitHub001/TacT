#include "application.hpp"

namespace min_app
{

Application::Application() : camera(*this), detector(*this), recorder(*this), aim(*this) {}

}  // namespace min_app
