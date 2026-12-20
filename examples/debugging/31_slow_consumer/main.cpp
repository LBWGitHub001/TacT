#include "application.hpp"

#include <iostream>

/// 复现覆盖和跳帧。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_31_slow_consumer::Application app;
  app.init();
  for (int i = 0; i < 5; ++i) app.camera.spin_once();
  app.receiver.spin_once();
  const auto result = app.receiver.result;
  std::cout << "latest=" << result << '\n';
  return result == 5 ? 0 : 1;
}
