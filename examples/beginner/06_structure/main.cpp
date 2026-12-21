#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  lesson_06_structure::Application app;
  auto & receiver = app.getComponent<lesson_06_structure::Receiver>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") receiver.limit = 2;
  app.init();
  const auto json = app.struct_for_view();
  std::cout << json << std::endl;
  if (json.find("RawSample") == std::string::npos) return 1;
  app.spin();
  return receiver.result == 6 + receiver.limit ? 0 : 1;
}
