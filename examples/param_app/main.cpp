#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

#include "application.hpp"

/// @param app 已发布参数的装配根
/// @return 有输出为 0，否则 1
int run(param_app::Application & app)
{
  app.init();
  std::cout << "struct_info:\n" << app.struct_info();

  const tact::ParamTable & params = app.source.parameter_.value();
  std::printf(
    "params amplitude=%.1f hertz=%.1f offset=%.1f r_yaw=%.1f radius=%.4f retry=%d\n",
    params.get<double>("source.amplitude"), params.get<double>("source.hertz"),
    params.get<double>("source.offset"), params.get<double>("ekf.r_yaw"),
    params.get<double>("ekf.outpost.radius"), params.get<int>("retry"));

  std::thread spinner([&] { app.spin(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(200));
  app.request_stop();
  spinner.join();
  return app.sink.count > 0 ? 0 : 1;
}

int main(int argc, char * argv[])
{
  if (argc > 1) {
    param_app::Application app(argv[1]);
    return run(app);
  }
  param_app::Application app;
  return run(app);
}
