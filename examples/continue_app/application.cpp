#include "application.hpp"

namespace continue_app
{

Application::Application() : camera(*this), detector(*this), solver(*this), aimer(*this), sink(*this) {}

}  // namespace continue_app
