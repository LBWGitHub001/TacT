#include "application.hpp"

#include <string_view>

int main(int argc, char ** argv)
{
  learn_02_wiring::Application app;
  auto & receiver = app.getComponent<learn_02_wiring::Receiver>();
  auto & source = app.getComponent<learn_02_wiring::Source>();
  if (argc == 2 && std::string_view(argv[1]) == "--fast") receiver.limit = 2;
  app.init();
  const auto json = app.struct_for_view();
  std::cout << json << std::endl;
  const auto children = json.find("\"children\"");
  const auto source_at = json.find("learn_02_wiring::Source", children);
  const auto receiver_at = json.find("learn_02_wiring::Receiver", children);
  if (children == std::string::npos || source_at == std::string::npos ||
      receiver_at == std::string::npos || source_at > receiver_at ||
      source.constructed >= receiver.constructed)
  {
    std::cout << "structure=unordered" << std::endl;
    return 1;
  }
  std::cout << "structure=Source-before-Receiver ctor_source=" << source.constructed
            << " ctor_receiver=" << receiver.constructed << std::endl;
  app.spin();
  return receiver.result == 6 + receiver.limit ? 0 : 1;
}
