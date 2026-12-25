#include "tact/core/check/check_application.hpp"
#include "tact/component/module.hpp"

struct Dummy : tact::Application<>
{};

struct OnlyResp : tact::Module<Dummy, tact::SelfTrigger, tact::ResponsePort<int, "Resp">>
{};

static_assert(tact::check_application<OnlyResp>());

int main() {}
