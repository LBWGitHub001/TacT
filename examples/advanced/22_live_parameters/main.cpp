#include "application.hpp"

#include <iostream>

/// 对照连续两拍的增益，只有初始化值与更新值都符合预期时返回 0。
int main()
{
  lesson_22_live_parameters::Application app;
  app.init();
  app.spin_once();
  const int before = app.monitor.gain;
  app.spin_once();
  const int after = app.monitor.gain;
  std::cout << "before=" << before << " after=" << after << '\n';
  return before == 3 && after == 7 ? 0 : 1;
}
