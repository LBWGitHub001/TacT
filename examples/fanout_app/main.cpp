#include <cstdio>
#include <iostream>
#include <vector>

#include "application.hpp"

namespace
{

void print_ids(const char * name, const std::vector<int> & ids)
{
  std::printf("%-8s frames:", name);
  for (int id : ids) {
    std::printf(" %d", id);
  }
  std::printf("\n");
}

}  // namespace

int main()
{
  fanout_app::Application app;
  app.init();
  std::cout << "struct_info:\n" << app.struct_info();

  // 一拍 = camera → detector → tracker → 三路分支。前 5 帧有装甲板，之后 3 帧丢失。
  for (int i = 0; i < 8; ++i) {
    app.camera.scene_armors = i < 5 ? 1 : 0;
    app.spin_once();
  }

  const auto sent = app.tracker.sent_ids.snapshot();
  const auto planned = app.planner.frame_ids.snapshot();
  const auto published = app.info.frame_ids.snapshot();
  const auto plotted = app.debug.frame_ids.snapshot();
  print_ids("tracker", sent);
  print_ids("planner", planned);
  print_ids("info", published);
  print_ids("debug", plotted);
  std::printf(
    "tracker=%s commands=%d last_valid=%d image_hits=%d\n",
    fanout_app::to_string(app.tracker.state()), app.sink.sent.load(),
    app.info.last_valid.load() ? 1 : 0, app.debug.image_hits.load());

  const bool same = sent == planned && sent == published && sent == plotted;
  return same && sent.size() == 8 ? 0 : 1;
}
