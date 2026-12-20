#include "application.hpp"

#include <iostream>

/// 请求与回复。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_17_service::Application app;
  app.init();
  app.spin();
  const auto result = app.client.applied;
  std::cout << "applied=" << result << '\n';
  return result == 80 ? 0 : 1;
}
