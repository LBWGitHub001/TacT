#ifndef TACT_PROJECTS_04_GIMBAL_CHASSIS_MODULES_STATION_HPP
#define TACT_PROJECTS_04_GIMBAL_CHASSIS_MODULES_STATION_HPP

#include <chrono>
#include <iostream>
#include <thread>
#include <utility>

#include "../methods/attitude.hpp"
#include "../methods/setpoint.hpp"
#include "../types.hpp"

namespace project_04_gimbal_chassis
{

struct Home : tact::Initial<Host>
{
  using Initial::Initial;
  void init() override { init_memory<int, "GimbalYaw">(0); }
};

struct Imu : tact::Device<Host, tact::OutPort<ImuSample, "ImuSample">>
{
  using Device::Device;
  tact::GlobalWrite<int, "GimbalYaw"> yaw;
  int published = 0;
  void init() override { InitBus(yaw); }
  void replay(ImuSample sample)
  {
    yaw.put(tact::Timestamp{sample.t}, wrap_yaw(sample.yaw));
    ++published;
    send<"ImuSample">(std::move(sample));
  }
};

struct GimbalServer : tact::Server<Host, int, "GimbalRequest", int, "GimbalReply">
{
  using Server::Server;
  int serve(const int & yaw) override { return wrap_yaw(yaw); }
};

struct ChassisServer : tact::Server<Host, int, "ChassisRequest", int, "ChassisReply">
{
  using Server::Server;
  int serve(const int & vx) override { return clamp_speed(vx); }
};

struct Operator;
struct Planner : tact::Process<Operator>
{
  using Process::Process;
  tact::GlobalRead<int, "GimbalYaw"> yaw;
  void init() override { InitBus(yaw); }
  int target(int desired) const
  {
    const int * measured = yaw.latest();
    return follow_yaw(measured ? *measured : 0, desired);
  }
};

struct Operator : tact::Module<Host, tact::Timer<80>, tact::ResponsePort<int, "GimbalRequest">,
                               tact::RequestPort<int, "GimbalReply">,
                               tact::ResponsePort<int, "ChassisRequest">,
                               tact::RequestPort<int, "ChassisReply">,
                               tact::OutPort<int, "DriveCommand">>
{
  using Module::Module;
  Planner planner{*this};
  int limit = 8;
  int confirmed = 0;
  int gimbal = 0;
  int chassis = 0;
  bool sent = false;
  void run() override
  {
    if (!sent)
    {
      deliver<"GimbalRequest">(planner.target(30 + confirmed));
      deliver<"ChassisRequest">(20 + confirmed);
      sent = true;
      return;
    }
    const auto * gyaw = take<"GimbalReply">();
    const auto * vx = take<"ChassisReply">();
    if (!gyaw || !vx) return;
    gimbal = *gyaw;
    chassis = *vx;
    send<"DriveCommand">(int{*vx});
    sent = false;
    ++confirmed;
    std::cout << "gimbal=" << gimbal << " chassis=" << chassis << " confirmed=" << confirmed
              << std::endl;
    if (confirmed >= limit) this->parent().request_stop();
  }
};

struct GimbalFollow : tact::Module<Host, tact::Listen<"ImuSample">, tact::InPort<ImuSample, "ImuSample">>
{
  using Module::Module;
  tact::GlobalRead<int, "GimbalYaw"> yaw;
  int last = 0;
  int seen = 0;
  bool slow = false;
  void init() override { InitBus(yaw); }
  void run() override
  {
    if (slow && seen == 0) std::this_thread::sleep_for(std::chrono::milliseconds(80));
    const ImuSample * sample = get<"ImuSample">();
    if (!sample) return;
    if (const int * value = yaw.latest()) last = *value;
    ++seen;
  }
};

struct ChassisDrive : tact::Module<Host, tact::Listen<"DriveCommand">, tact::InPort<int, "DriveCommand">>
{
  using Module::Module;
  int last = 0;
  void run() override
  {
    if (const int * speed = get<"DriveCommand">()) last = *speed;
  }
};

struct Replay : tact::Module<Host, tact::Timer<80>, tact::Depends<Imu>>
{
  using Module::Module;
  int tick = 0;
  int limit = 12;
  void run() override
  {
    if (tick >= limit) return;
    getComponent<Imu>().replay({tick, 4 * tick});
    ++tick;
  }
};

struct Watchdog : tact::Module<Host, tact::Timer<50>>
{
  using Module::Module;
  int ticks = 0;
  int limit = 80;
  void run() override
  {
    if (++ticks >= limit) this->parent().request_stop();
  }
};

}  // namespace project_04_gimbal_chassis

#endif
