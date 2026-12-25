#ifndef TACT_PROJECTS_03_RADAR_STATION_MODULES_STATION_HPP
#define TACT_PROJECTS_03_RADAR_STATION_MODULES_STATION_HPP

#include <iostream>
#include <utility>

#include "../methods/pair.hpp"
#include "../methods/track.hpp"
#include "../types.hpp"

namespace project_03_radar_station
{

struct LeftCamera : tact::Device<Host, tact::OutPort<Sample, "LeftSample">>
{
  using Device::Device;
  int published = 0;
  void replay(Sample sample)
  {
    ++published;
    send<"LeftSample">(std::move(sample));
  }
};

struct RightCamera : tact::Device<Host, tact::OutPort<Sample, "RightSample">>
{
  using Device::Device;
  int published = 0;
  void replay(Sample sample)
  {
    ++published;
    send<"RightSample">(std::move(sample));
  }
};

struct Fusion : tact::Module<Host, tact::Signal, tact::InPort<Sample, "LeftSample">,
                             tact::InPort<Sample, "RightSample">, tact::OutPort<Pair, "FusedTrack">>
{
  using Module::Module;
  int paired = 0;
  int mismatches = 0;
  int last_x = 0;
  void run() override
  {
    const Sample * left = get<"LeftSample">();
    const Sample * right = get<"RightSample">();
    if (!left || !right || !stamps_match(left->stamp, right->stamp))
    {
      ++mismatches;
      std::cout << "mismatch left=" << (left ? left->stamp : -1)
                << " right=" << (right ? right->stamp : -1) << std::endl;
      return;
    }
    last_x = fuse_x(left->x, right->x);
    ++paired;
    send<"FusedTrack">(Pair{left->id, left->stamp, last_x});
  }
};

struct Tracker;
struct Count : tact::Process<Tracker>
{
  using Process::Process;
  tact::LocalRW<int, "TrackHits"> hits;
  void init() override { InitBus(hits); }
  void run() override { hits.put(next_hits(hits.get_or(0))); }
};

struct Tracker : tact::Module<Host, tact::Listen<"FusedTrack">, tact::InPort<Pair, "FusedTrack">,
                              tact::OutPort<Pair, "TrackReport">>
{
  using Module::Module;
  Count count{*this};
  tact::LocalRW<int, "TrackHits"> hits;
  tact::LocalRW<int, "LastX"> last;
  int reports = 0;
  void init() override
  {
    InitBus(hits);
    InitBus(last);
  }
  void run() override
  {
    const Pair * pair = get<"FusedTrack">();
    if (!pair) return;
    count.run();
    last.put(pair->x);
    ++reports;
    send<"TrackReport">(Pair{pair->id, pair->stamp, pair->x});
  }
};

struct Reporter : tact::Module<Host, tact::Listen<"TrackReport">, tact::InPort<Pair, "TrackReport">>
{
  using Module::Module;
  int received = 0;
  int last_x = 0;
  void run() override
  {
    const Pair * pair = get<"TrackReport">();
    if (!pair) return;
    last_x = pair->x;
    ++received;
    std::cout << "paired=" << received << " x=" << last_x << std::endl;
  }
};

struct Replay : tact::Module<Host, tact::Timer<120>,
                             tact::Depends<LeftCamera, RightCamera, Fusion>>
{
  using Module::Module;
  int tick = 0;
  int seed = 0;
  int limit = 6;
  bool swap = false;
  bool drop = false;
  void run() override
  {
    if (tick >= limit)
    {
      this->parent().request_stop();
      return;
    }
    const int stamp = 100 + tick;
    getComponent<LeftCamera>().replay({tick, stamp, 10 + tick + seed});
    if (!(drop && tick == 1))
    {
      const int right_stamp = swap ? stamp + 1 : stamp;
      getComponent<RightCamera>().replay({tick, right_stamp, 12 + tick + seed});
    }
    getComponent<Fusion>().notify();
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

}  // namespace project_03_radar_station

#endif
