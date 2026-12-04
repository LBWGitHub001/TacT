#include "framework/preset/module/application.hpp"

struct T {};

int main()
{
  tact::Application<> app;
  (void)app.CreateLocalBus<int, T>();
}
