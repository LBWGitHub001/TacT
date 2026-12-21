#include <string>

#include "tact/component/module.hpp"

struct Dummy : tact::Application<>
{};

struct Pair : tact::Module<
                  Dummy,
                  tact::SelfTrigger,
                  tact::OutPort<int, "N">,
                  tact::InPort<int, "N">>
{
  void go() { this->send<"N">(std::string("nope")); }
};

int main()
{
  Dummy app;
  Pair pair(app);
  pair.go();
}
