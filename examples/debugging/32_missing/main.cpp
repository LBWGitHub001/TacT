#include "application.hpp"

#include <iostream>

/// 处理数据尚未到达。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_32_missing::Application app;
  app.init();
  app.aim.spin_once();
  const bool missing = app.aim.result == -1;
  app.imu.spin_once();
  app.aim.spin_once();
  std::cout << "missing=" << missing << " recovered=" << app.aim.result << '\n';
  return missing == 1 && app.aim.result == 15 ? 0 : 1;
}
