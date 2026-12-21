#include "tact/tact.hpp"

struct App : tact::Application<>
{};
struct Out
{};
struct Ctrl
{};

struct S : tact::DataSelector<App, int, "Out", "Ctrl">
{
  using DataSelector::DataSelector;
};

int main()
{
  App app;
  S sel(app);
  (void)sel;
}
