#include "application.hpp"

namespace lesson_30_duplicate
{
/// 两个生产者同时声明 MainFrame。把第二个改回 Backup 即可消除冲突。
using Duplicate =
    tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, tact::Topic<"MainFrame">>>;
static_assert(tact::check_application<Primary, Duplicate, Preview, Archive>());
}  // namespace lesson_30_duplicate

int main() {}
