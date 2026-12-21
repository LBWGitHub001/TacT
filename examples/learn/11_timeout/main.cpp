#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  bool fast = false;
  bool slow = false;
  bool delivery = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--slow") slow = true;
    if (arg == "--delivery") delivery = true;
  }
  if (delivery)
  {
    learn_11_timeout::DeliveryApp app;
    auto & controller = app.getComponent<learn_11_timeout::Controller>();
    auto & motor = app.getComponent<learn_11_timeout::Motor>();
    app.diagnostics.delivery_budget = std::chrono::milliseconds(40);
    if (fast) controller.limit = 4;
    motor.slow = slow;
    app.init();
    app.spin();
    std::cout << "confirmed=" << controller.confirmed << std::endl;
    return controller.confirmed == controller.limit ? 0 : 1;
  }
  learn_11_timeout::RunApp app;
  auto & detector = app.getComponent<learn_11_timeout::Detector>();
  app.diagnostics.run_budget = std::chrono::milliseconds(40);
  if (fast) detector.limit = 4;
  detector.slow = slow;
  app.init();
  app.spin();
  std::cout << "processed=" << detector.processed << std::endl;
  return detector.processed == detector.limit ? 0 : 1;
}
