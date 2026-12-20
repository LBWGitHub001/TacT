#include "application.hpp"

#include <iostream>

/// 无载荷唤醒。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_19_signal::Application app;
  app.init();
  app.reset.notify();
  app.spin();
  const auto result = app.reset.count;
  std::cout << "resets=" << result << '\n';
  return result == 1 ? 0 : 1;
}
