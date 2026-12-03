#include "framework/plugin/plugin.hpp"

struct T {};

int main()
{
  refactor::Application<> app;
  (void)app.CreateLocalBus<int, T>();
}
