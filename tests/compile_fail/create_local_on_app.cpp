#include "framework/plugin/plugin.hpp"

struct T {};

int main()
{
  ckyf::Application<> app;
  (void)app.CreateLocalBus<int, T>();
}
