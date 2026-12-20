#include "application.hpp"

#include <iostream>

/// 写入初值。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_10_initial::Application app;
  app.init();
  app.spin_once();
  const auto result = app.aim.result;
  std::cout << "initial=" << result << '\n';
  return result == 8 ? 0 : 1;
}
