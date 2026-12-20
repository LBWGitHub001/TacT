#include "application.hpp"

#include <iostream>

/// 串联三级管线。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_05_pipeline::Application app;
  app.init();
  app.spin_once();
  const auto result = app.receiver.result;
  std::cout << "calibrated=" << result << '\n';
  return result == 5 ? 0 : 1;
}
