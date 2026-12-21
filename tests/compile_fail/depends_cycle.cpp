#include "tact/tact.hpp"
using Host = tact::Application<>;
struct B;
struct A : tact::Module<Host, tact::Timer<1>, tact::Depends<B>> { using Module::Module; };
struct B : tact::Module<Host, tact::Timer<1>, tact::Depends<A>> { using Module::Module; };
int main() { tact::Application<A, B> app; }
