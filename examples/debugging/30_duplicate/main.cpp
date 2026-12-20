#include "application.hpp"

#include <iostream>

/// 排查重复输出。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_30_duplicate::Application app;
  app.init();
  app.spin_once();
  std::cout << "main=" << app.preview.result << " backup=" << app.archive.result << '\n';
  return app.preview.result == 1 && app.archive.result == 2 ? 0 : 1;
}
