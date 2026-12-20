#include "application.hpp"

#include <iostream>

/// 发布与接收。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_02_ports::Application app;
  app.init();
  app.spin_once();
  const auto result = app.receiver.result;
  std::cout << "sample=" << result << '\n';
  return result == 7 ? 0 : 1;
}
