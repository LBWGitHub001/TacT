#include <cstdio>

#include "application.hpp"
#include "tact/tact.hpp"

int main()
{
  min_app::Application app;
  app.init();
  app.CreateGlobalBus<min_app::Transform, tact::Topic<"GimbalPose">>().put(tact::Timestamp{0},
                                                                           min_app::Transform{2});
  app.spin_once();
  std::printf(
    "frame=%d recorded=%d detections=%d\n",
    app.camera.next_id - 1,
    app.recorder.last_id,
    app.aim.last.count);
  return app.aim.last.count >= 0 && app.recorder.last_id == 0 ? 0 : 1;
}
