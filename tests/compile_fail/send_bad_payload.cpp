#include <string>

#include "tact/component/module.hpp"

struct Dummy : tact::Application<>
{};

struct Src : tact::Module<Dummy, tact::SelfTrigger, tact::OutPort<int, "N">>
{
  using Module::Module;
  void go() { this->send<"N">(std::string("nope")); }
};

int main()
{
  Dummy app;
  Src src(app);
  src.go();
}
