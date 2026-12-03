#include "framework/module/module.hpp"

struct T {};
struct U {};

struct Dummy : ckyf::Application<>
{};

struct M : ckyf::Module<Dummy, ckyf::SelfTrigger, ckyf::InPort<int, T>>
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
