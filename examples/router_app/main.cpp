#include <cstdio>

#include "application.hpp"

int main()
{
  router_app::Application app;
  app.init();
  app.controller.mask.store(~0ull);
  app.controller.index.store(0);
  app.spin_once();

  app.controller.mask.store(1ull << 1);
  app.controller.index.store(1);
  app.spin_once();

  std::printf(
    "a=%d b=%d picked=%d last_picked=%d\n",
    app.sink_a.count,
    app.sink_b.count,
    app.sink.count,
    app.sink.last_id);
  return app.sink_a.count == 1 && app.sink_b.count == 2 && app.sink.count == 2 &&
             app.sink.last_id == 1
           ? 0
           : 1;
}
