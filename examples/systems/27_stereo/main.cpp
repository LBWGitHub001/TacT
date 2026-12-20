#include "application.hpp"

#include <iostream>

/// 并行双相机。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_27_stereo::Application app;
  app.init();
  std::jthread left([&] { app.left.on_frame(42); });
  std::jthread right([&] { app.right.on_frame(42); });
  left.join();
  right.join();
  app.spin_once();
  const auto result = app.stereo.paired;
  std::cout << "paired=" << result << '\n';
  return result == 42 ? 0 : 1;
}
