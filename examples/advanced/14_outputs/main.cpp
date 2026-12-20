#include "application.hpp"

#include <iostream>

/// 显式多路输出。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_14_outputs::Application app;
  app.init();
  app.spin_once();
  std::cout << "preview=" << app.preview.result << " record=" << app.recorder.result << '\n';
  return app.preview.result == 42 && app.recorder.result == 42 ? 0 : 1;
}
