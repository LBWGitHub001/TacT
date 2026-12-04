#include "application.hpp"

namespace router_app
{

Application::Application()
    : controller(*this),
      camera(*this),
      source_a(*this),
      source_b(*this),
      fanout(*this),
      selector(*this),
      sink_a(*this),
      sink_b(*this),
      sink(*this)
{}

}  // namespace router_app
