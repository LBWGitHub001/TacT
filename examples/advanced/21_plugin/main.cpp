#include "application.hpp"

#include <iostream>

/// 组合自定义插件。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_21_plugin::Application app;
  app.init();
  const auto result = app.probe.boots;
  std::cout << "boots=" << result << '\n';
  return result == 1 ? 0 : 1;
}
