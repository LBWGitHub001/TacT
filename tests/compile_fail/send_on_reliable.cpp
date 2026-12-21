#include "tact/component/module.hpp"

struct Dummy : tact::Application<>
{};

struct Svc : tact::Module<
                 Dummy,
                 tact::SelfTrigger,
                 tact::ResponsePort<int, "Ack">,
                 tact::RequestPort<int, "Ack">>
{
  void go() { this->send<"Ack">(1); }
};

int main()
{
  Dummy app;
  Svc svc(app);
  svc.go();
}
