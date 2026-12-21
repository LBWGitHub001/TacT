#include "application.hpp"

namespace lesson_30_duplicate
{
/// 两个生产者同时声明 MainFrame。主诊断是 [TACT-E1003]。
/// Archive 仍听 BackupFrame，日志里可能还有 [TACT-E1001]。先把第二个生产者改回 BackupFrame。
using Duplicate =
    tact::Module<Host, tact::SelfTrigger, tact::OutPort<int, "MainFrame">>;
struct BrokenApplication : tact::Application<Primary, Duplicate, Preview, Archive>
{};
}  // namespace lesson_30_duplicate

int main() {}
