#include "application.hpp"

namespace fanout_app
{

Application::Application()
    : camera(*this),
      detector(*this),
      tracker(*this),
      planner(*this),
      sink(*this),
      info(*this),
      debug(*this)
{}

}  // namespace fanout_app
