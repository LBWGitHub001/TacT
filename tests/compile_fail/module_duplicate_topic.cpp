#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : ckyf::Application<>
{};

struct Bad : ckyf::Module<
               Dummy,
               ckyf::SelfTrigger,
               ckyf::OutPort<int, Topic>,
               ckyf::InPort<int, Topic>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
