#include "framework/module/module.hpp"

struct T {};
struct U {};

struct Dummy : refactor::Application<>
{};

struct M : refactor::Module<Dummy, refactor::SelfTrigger, refactor::OutPort<int, T>>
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
