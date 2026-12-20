#include "application.hpp"

#include <iostream>

/// 动态选择输入。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_16_selector::Application app;
  app.init();
  app.spin_once();
  const int first = app.receiver.result;
  app.control.index = 1;
  app.spin_once();
  std::cout << "main=" << first << " backup=" << app.receiver.result << '\n';
  return first == 10 && app.receiver.result == 20 ? 0 : 1;
}
