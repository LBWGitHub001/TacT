#include "framework/module/module.hpp"

struct Topic {};

struct Dummy : refactor::Application<>
{};

struct Bad : refactor::Module<
               Dummy,
               refactor::SelfTrigger,
               refactor::OutPort<int, Topic>,
               refactor::InPort<int, Topic>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
