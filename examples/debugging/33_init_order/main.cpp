#include "application.hpp"

#include <iostream>

/// 诊断未初始化调用。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_33_init_order::Application app;

  bool rejected = false;
  try {
    app.spin_once();
  } catch (const std::logic_error &) {
    rejected = true;
  }
  app.init();
  app.spin_once();
  std::cout << "rejected=" << rejected << " ticks=" << app.counter.ticks << '\n';
  return rejected == 1 && app.counter.ticks == 1 ? 0 : 1;
}
