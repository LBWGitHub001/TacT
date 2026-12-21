#include "tact/tact.hpp"

struct App : tact::Application<>
{};
struct In
{};
struct Ctrl
{};

struct F : tact::DataFanout<App, int, "In", "Ctrl">
{
  using DataFanout::DataFanout;
};

int main()
{
  App app;
  F fan(app);
  (void)fan;
}
