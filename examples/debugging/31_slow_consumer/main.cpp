#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_31_slow_consumer::Application app;
  auto & receiver = app.getComponent<lesson_31_slow_consumer::Receiver>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") receiver.limit = 2;
  // 跳帧在此预览中可接受。严格模式只升级执行超时。
  app.diagnostics.escalate.insert(tact::diag::W2002);
  app.diagnostics.max_skip_ratio = 0.1;
  app.diagnostics.min_consumes = 2;
  app.init();
  app.spin();
  return receiver.result > receiver.reads ? 0 : 1;
}
