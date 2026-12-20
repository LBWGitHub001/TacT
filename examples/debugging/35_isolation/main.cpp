#include "application.hpp"

#include <iostream>

/// 验证应用实例隔离。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_35_isolation::Application app;
  app.init();
  lesson_35_isolation::Application other;
  other.init();
  app.spin_once();
  app.spin_once();
  other.spin_once();
  std::cout << "first=" << app.receiver.result << " second=" << other.receiver.result << '\n';
  return app.receiver.result == 2 && other.receiver.result == 1 ? 0 : 1;
}
