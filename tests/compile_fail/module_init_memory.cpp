#include "tact/tact.hpp"

struct Topic
{};

struct App : tact::Application<>
{};

struct Mod : tact::Module<App, tact::SelfTrigger>
{
  using Module::Module;

  void init() override { (void)this->init_memory<int, Topic>(1); }
};

int main()
{
  App app;
  Mod mod(app);
  app.init();
}
