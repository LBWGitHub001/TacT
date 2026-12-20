#include "application.hpp"

#include <iostream>

/// 读取 YAML 参数。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_12_parameter::Application app;
  app.init();
  app.spin_once();
  const auto result = app.gain.value;
  std::cout << "gain=" << result << '\n';
  return result == 3 ? 0 : 1;
}
