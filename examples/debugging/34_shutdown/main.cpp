#include "application.hpp"

#include <iostream>

/// 唤醒等待线程并退出。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_34_shutdown::Application app;
  app.init();
  app.spin();
  const auto result = app.idle.calls;
  std::cout << "idle_calls=" << result << '\n';
  return result == 0 ? 0 : 1;
}
