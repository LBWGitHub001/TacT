#include "framework/module/module.hpp"

struct T1 {};
struct T2 {};

struct Dummy : ckyf::Application<>
{};

struct Bad : ckyf::Module<
               Dummy,
               ckyf::InputTrigger,
               ckyf::InPort<int, T1>,
               ckyf::InPort<int, T2>>
{};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
