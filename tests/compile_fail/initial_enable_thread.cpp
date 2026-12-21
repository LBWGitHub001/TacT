#include "tact/component/application.hpp"
#include "tact/core/plugin/enable_thread.hpp"
#include "tact/core/plugin/plugin.hpp"

struct App : tact::Application<>
{};

struct Bad : tact::Plugin<App, tact::layer::Initial, tact::enable_thread>
{
  using Plugin::Plugin;
};

int main()
{
  App app;
  Bad bad(app);
  (void)bad;
}
