#include "application.hpp"

#include <iostream>

/// 按时间戳查历史。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_11_timestamp::Application app;
  app.init();
  app.spin_once();
  const auto result = app.aim.result;
  std::cout << "historical=" << result << '\n';
  return result == 12 ? 0 : 1;
}
