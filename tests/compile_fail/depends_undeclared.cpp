#include "tact/tact.hpp"
using Host = tact::Application<>;
struct A : tact::Initial<Host> { using Initial::Initial; };
struct B : tact::Module<Host, tact::Timer<1>>
{
  using Module::Module;
  void run() override { (void)getComponent<A>(); }
};
int main() { tact::Application<A, B> app; }
