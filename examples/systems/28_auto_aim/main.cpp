#include "application.hpp"

#include <iostream>

/// 装配完整自瞄回放。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_28_auto_aim::Application app;
  app.init();
  app.camera.replay({42, 327, true}, 3);
  app.spin_once();
  const int correction = app.uart.last.correction;
  app.camera.replay({43, 327, true}, std::nullopt);
  app.spin_once();
  app.camera.replay({44, 327, false}, 5);
  app.spin_once();
  app.spin_once();  // 重复调度不重复发指令。
  std::cout << "correction=" << correction << " valid=" << app.uart.accepted
            << " invalid=" << app.uart.rejected << '\n';
  return correction == 10 && app.uart.accepted == 1 && app.uart.rejected == 2 &&
                 app.uart.last.id == 44 && !app.uart.last.valid
             ? 0
             : 1;
}
