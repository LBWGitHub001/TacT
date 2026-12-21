#include "tact/tact.hpp"
using Host = tact::Application<>;
struct Boot : tact::Initial<Host> { using Initial::Initial; };
int main() { tact::System<Boot, Boot> app; }
