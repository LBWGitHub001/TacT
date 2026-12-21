#include "tact/tact.hpp"
using Host = tact::Application<>;
struct Needed : tact::Initial<Host>
{
  using Initial::Initial;
};
struct Client : tact::Module<Host, tact::Timer<1>, tact::Depends<Needed>>
{
  using Module::Module;
};
int main() { tact::Application<Client> app; }
