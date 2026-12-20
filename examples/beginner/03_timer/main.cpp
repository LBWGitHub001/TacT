#include "application.hpp"

#include <iostream>

/// 周期触发。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_03_timer::Application app;
  app.init();
  app.spin();
  const auto result = app.clock.ticks;
  std::cout << "ticks=" << result << '\n';
  return result == 3 ? 0 : 1;
}
