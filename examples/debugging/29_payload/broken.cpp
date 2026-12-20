#include "application.hpp"

namespace lesson_29_payload
{
/// 故意用 double 接收 int。改为 int 后可通过语法检查。
using WrongReceiver =
    tact::Module<Host, tact::SelfTrigger, tact::InPort<double, tact::Topic<"RawSample">>>;
static_assert(tact::check_application<Source, WrongReceiver>());
}  // namespace lesson_29_payload

int main() {}
