#include "framework/preset/module/application.hpp"

struct Topic
{};

int main()
{
  tact::Application<> app;
  (void)app.CreateGlobalBus<int, Topic>();
}
