#include "application.hpp"

namespace server_app
{

Application::Application() : server(*this), caller(*this) {}

}  // namespace server_app
