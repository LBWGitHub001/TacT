#include "application.hpp"

#include <iostream>

/// 拆分同步过程。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_07_process::Application app;
  app.init();
  app.spin_once();
  const auto result = app.detector.error;
  std::cout << "offset=" << result << '\n';
  return result == 7 ? 0 : 1;
}
