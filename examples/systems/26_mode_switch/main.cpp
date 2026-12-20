#include "application.hpp"

#include <iostream>

/// 切换自瞄与能量机关。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_26_mode_switch::Application app;
  app.init();
  app.spin_once();
  const int first = app.receiver.result;
  app.policy.mask = 2;
  app.control.index = 1;
  app.spin_once();
  std::cout << "aim=" << first << " buff=" << app.receiver.result << '\n';
  return first == 10 && app.receiver.result == 200 ? 0 : 1;
}
