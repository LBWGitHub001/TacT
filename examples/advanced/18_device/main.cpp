#include "application.hpp"

#include <iostream>

/// 接入设备回调。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_18_device::Application app;
  app.init();
  std::jthread sdk([&] { app.camera.on_frame(42); });
  app.spin();
  sdk.join();
  const auto result = app.receiver.result;
  std::cout << "frame=" << result << '\n';
  return result == 42 ? 0 : 1;
}
