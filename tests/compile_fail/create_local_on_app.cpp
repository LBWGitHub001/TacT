#include "tact/component/application.hpp"

struct T {};

int main()
{
  tact::Application<> app;
  (void)app.CreateLocalBus<int, T>();
}
