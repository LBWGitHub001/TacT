#include "framework/module/module.hpp"

struct T {};
struct U {};

struct Dummy : ckyf::Application<>
{};

struct M : ckyf::Module<Dummy, ckyf::SelfTrigger, ckyf::OutPort<int, T>>
{
  using Module::Module;
  void foo() { send<U>(1); }
};

int main()
{
  Dummy app;
  M m(app);
  m.foo();
}
