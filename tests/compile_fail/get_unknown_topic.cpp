#include "framework/module/module.hpp"

struct T {};
struct U {};

struct Dummy : refactor::Application<>
{};

struct M : refactor::Module<Dummy, refactor::SelfTrigger, refactor::InPort<int, T>>
{
  using Module::Module;
  void foo() { (void)get<U>(); }
};

int main()
{
  Dummy app;
  M m(app);
  m.foo();
}
