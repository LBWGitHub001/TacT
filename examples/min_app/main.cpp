#include <cstdio>

#include "application.hpp"
#include "framework/data/data_handle.hpp"
#include "framework/data/timestamp.hpp"

int main()
{
  min_app::Application app;
  app.CreateGlobalBus<min_app::Transform, min_app::GimbalFrame>().put(
    refactor::Timestamp{0},
    refactor::DataHandle<min_app::Transform>(min_app::Transform{2}));
  app.camera.run();
  app.detector.run();
  app.recorder.run();
  app.aim.run();
  std::printf(
    "frame=%d recorded=%d detections=%d\n",
    app.camera.next_id - 1,
    app.recorder.last_id,
    app.aim.last.count);
  return app.aim.last.count >= 0 && app.recorder.last_id == 0 ? 0 : 1;
}
