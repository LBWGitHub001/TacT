#include "application.hpp"

#include <iostream>

/// 自定义触发条件。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_20_custom_trigger::Application app;
  app.init();
  app.capture.pulse();
  app.capture.pulse();
  app.spin();
  const auto result = app.capture.frames;
  std::cout << "captures=" << result << '\n';
  return result == 1 ? 0 : 1;
}
