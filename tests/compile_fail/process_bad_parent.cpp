#include "tact/component/application.hpp"
#include "tact/component/process.hpp"

struct Dummy : tact::Application<>
{};

struct Bad : tact::Process<Dummy>
{
  using Process::Process;
};

int main()
{
  Dummy app;
  Bad bad(app);
  (void)bad;
}
