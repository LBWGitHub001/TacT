#include "tact/component/application.hpp"
#include "tact/core/plugin/enable_trigger.hpp"
#include "tact/core/plugin/plugin.hpp"
#include "tact/core/trigger/triggers.hpp"

struct App : tact::Application<>
{};

struct Bad : tact::Plugin<App, tact::layer::Device, tact::enable_trigger<Bad, tact::SelfTrigger>>
{
  using Plugin::Plugin;
};

int main()
{
  App app;
  Bad bad(app);
  (void)bad;
}
