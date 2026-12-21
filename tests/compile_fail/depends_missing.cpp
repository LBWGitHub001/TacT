#include "tact/tact.hpp"
using Host = tact::Application<>;
struct A : tact::Initial<Host> { using Initial::Initial; };
struct B : tact::Module<Host, tact::Timer<1>, tact::Depends<A>> { using Module::Module; };
int main() { tact::Application<B> app; }
