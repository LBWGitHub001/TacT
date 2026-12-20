#include "application.hpp"

#include <iostream>

/// 按掩码分发。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_15_fanout::Application app;
  app.init();
  app.spin_once();
  app.policy.mask = 2;
  app.spin_once();
  std::cout << "preview=" << app.preview.result << " record=" << app.recorder.result << '\n';
  return app.preview.result == 1 && app.recorder.result == 2 ? 0 : 1;
}
