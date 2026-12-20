#include "application.hpp"

#include <iostream>

/// 运行第一拍。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_01_hello::Application app;
  app.init();
  app.spin_once();
  const auto result = app.heartbeat.ticks;
  std::cout << "ticks=" << result << '\n';
  return result == 1 ? 0 : 1;
}
