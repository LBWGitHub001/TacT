#include "application.hpp"

#include <iostream>

/// 导出系统结构。输出可核对的结果，实验条件不满足时返回非零状态。
int main()
{
  lesson_06_structure::Application app;
  app.init();
  const auto json = app.struct_for_view();
  std::cout << json << '\n';
  return json.find("RawSample") != std::string::npos ? 0 : 1;
}
