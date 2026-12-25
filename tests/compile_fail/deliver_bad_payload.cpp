#include "tact/tact.hpp"

struct NonConstructible
{
  int x;
  explicit NonConstructible(int v) : x(v) {}
};

struct Host : tact::Application<> {};
struct BadDeliver : tact::Module<Host, tact::Timer<10>, tact::ResponsePort<NonConstructible, "R">>
{
  using Module::Module;
  void run() override
  {
    deliver<"R">("bad");
  }
};

int main()
{
  Host app;
  BadDeliver mod(app);
  mod.run();
  return 0;
}
