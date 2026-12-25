#include "tact/tact.hpp"

struct Host : tact::Application<> {};
struct BadAll : tact::Module<Host, tact::ListenAll<"A", "B">, tact::InPort<int, "A">>
{
  using Module::Module;
  void run() override {}
};

int main()
{
  Host app;
  BadAll mod(app);
  return 0;
}
