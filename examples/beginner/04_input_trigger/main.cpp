#include "application.hpp"

#include <iostream>

/// 按输入唤醒。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_04_input_trigger::Application app;
  app.init();
  app.spin();
  const auto result = app.receiver.result;
  std::cout << "received=" << result << '\n';
  return result == 7 ? 0 : 1;
}
