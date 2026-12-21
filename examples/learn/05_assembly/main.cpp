#include "application.hpp"

#include <string_view>
#include <thread>

int main(int argc, char ** argv)
{
  bool fast = false;
  bool isolate = false;
  bool feedback = false;
  for (int i = 1; i < argc; ++i)
  {
    const std::string_view arg(argv[i]);
    if (arg == "--fast") fast = true;
    if (arg == "--isolate") isolate = true;
    if (arg == "--feedback") feedback = true;
  }
  if (feedback)
  {
    learn_05_assembly::FeedbackApp app;
    auto & ping = app.getComponent<learn_05_assembly::Ping>();
    if (fast) ping.limit = 2;
    app.init();
    app.spin();
    std::cout << "feedback_ok=" << app.getComponent<learn_05_assembly::Pong>().last << std::endl;
    return app.getComponent<learn_05_assembly::Pong>().last >= 1 ? 0 : 1;
  }
  if (isolate)
  {
    learn_05_assembly::g_init_order = 0;
    learn_05_assembly::PipelineApp first;
    learn_05_assembly::g_init_order = 0;
    learn_05_assembly::PipelineApp second;
    const int n = fast ? 2 : 4;
    first.getComponent<learn_05_assembly::Source>().limit = n;
    second.getComponent<learn_05_assembly::Source>().limit = n;
    first.getComponent<learn_05_assembly::Sink>().limit = n;
    second.getComponent<learn_05_assembly::Sink>().limit = n;
    first.getComponent<learn_05_assembly::Source>().sample = 7;
    second.getComponent<learn_05_assembly::Source>().sample = 20;
    first.init();
    second.init();
    std::jthread worker([&] { first.spin(); });
    second.spin();
    worker.join();
    const int a = first.getComponent<learn_05_assembly::Sink>().result;
    const int b = second.getComponent<learn_05_assembly::Sink>().result;
    std::cout << "first=" << a << " second=" << b << std::endl;
    return a != b && a > 0 && b > 0 ? 0 : 1;
  }
  learn_05_assembly::g_init_order = 0;
  learn_05_assembly::PipelineApp app;
  auto & source = app.getComponent<learn_05_assembly::Source>();
  auto & mid = app.getComponent<learn_05_assembly::Mid>();
  auto & sink = app.getComponent<learn_05_assembly::Sink>();
  if (fast)
  {
    source.limit = 2;
    sink.limit = 2;
  }
  app.init();
  const auto json = app.struct_for_view();
  const auto children = json.find("\"children\"");
  const bool source_first =
      json.find("learn_05_assembly::Source", children) <
      json.find("learn_05_assembly::Mid", children);
  std::cout << json << std::endl;
  std::cout << "init_source=" << source.init_order << " init_mid=" << mid.init_order
            << " init_sink=" << sink.init_order << std::endl;
  app.spin();
  return source_first && source.init_order == 1 && mid.init_order == 2 && sink.result > 0 ? 0 : 1;
}
