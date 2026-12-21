#include "application.hpp"

namespace learn_02_wiring
{
/// 故意用 double 接收 int。主诊断是 [TACT-E1005]。把 double 改回 int 后可通过。
using WrongReceiver =
    tact::Module<Host, tact::SelfTrigger, tact::InPort<double, "RawSample">>;
struct BrokenApplication : tact::Application<Source, WrongReceiver>
{};
}  // namespace learn_02_wiring

int main() {}
