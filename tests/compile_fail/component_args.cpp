#include "tact/tact.hpp"
using Host = tact::Application<>;
struct A : tact::Initial<Host> { A(Host & host, int) : Initial(host) {} };
int main() { tact::Application<A> app; }
