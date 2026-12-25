#ifndef TACT_PROJECTS_05_REFEREE_STATION_MODULES_STATION_HPP
#define TACT_PROJECTS_05_REFEREE_STATION_MODULES_STATION_HPP

#include <cstdint>
#include <iostream>
#include <utility>

#include "../methods/fsm.hpp"
#include "../methods/hud.hpp"
#include "../types.hpp"

namespace project_05_referee_station
{

struct Diagnostic
{
  int boots = 0;
};

struct Probe : tact::Plugin<Host, tact::layer::Initial, Diagnostic>
{
  using Plugin::Plugin;
  void init() override { ++boots; }
};

struct Referee : tact::Device<Host, tact::OutPort<Event, "RawEvent">>
{
  using Device::Device;
  int published = 0;
  void replay(Event event)
  {
    ++published;
    send<"RawEvent">(std::move(event));
  }
};

using Split =
    tact::DataFanout<Host, Event, "RawEvent", "EventRouteMask", "HudEvent", "LogEvent">;

struct Hud;
struct Advance : tact::Process<Hud>
{
  using Process::Process;
  int apply(int phase, int hp) const { return next_phase(phase, hp); }
};

struct Hud : tact::Module<Host, tact::Listen<"HudEvent">, tact::Depends<tact::Parameter<Host>>,
                          tact::InPort<Event, "HudEvent">, tact::OutPort<int, "MatchPhase">>
{
  using Module::Module;
  Advance advance{*this};
  tact::LocalRW<int, "PhaseState"> phase;
  tact::ParamReader params;
  tact::ParamRef<int> warn_hp;
  int count = 0;
  int last = 0;
  int last_phase = 0;
  int warnings = 0;
  void init() override
  {
    InitBus(phase);
    initParam(params);
    warn_hp = params.ref<int>("hp_warn");
  }
  void run() override
  {
    const Event * event = get<"HudEvent">();
    if (!event) return;
    last = hud_code(event->phase, event->hp);
    last_phase = advance.apply(event->phase, event->hp);
    phase.put(last_phase);
    if (low_hp(event->hp, *warn_hp)) ++warnings;
    ++count;
    send<"MatchPhase">(int{last_phase});
    std::cout << "phase=" << last_phase << " hp=" << event->hp << " warn=" << warnings << std::endl;
  }
};

struct Log : tact::Module<Host, tact::Listen<"LogEvent">, tact::InPort<Event, "LogEvent">>
{
  using Module::Module;
  int count = 0;
  int last_hp = 0;
  void run() override
  {
    const Event * event = get<"LogEvent">();
    if (!event) return;
    last_hp = event->hp;
    ++count;
  }
};

struct Status : tact::Module<Host, tact::Listen<"MatchPhase">, tact::InPort<int, "MatchPhase">>
{
  using Module::Module;
  int last = 0;
  void run() override
  {
    if (const int * phase = get<"MatchPhase">()) last = *phase;
  }
};

struct Tuner : tact::Module<Host, tact::Timer<100>, tact::Depends<tact::Parameter<Host>>>
{
  using Module::Module;
  tact::ParamReader params;
  int sample = 0;
  int limit = 6;
  int before = 0;
  int after = 0;
  bool live = true;
  void init() override { initParam(params); }
  void run() override
  {
    if (sample == 0) before = params.get<int>("hp_warn");
    if (live && sample == 2) getComponent<tact::Parameter<Host>>().set("hp_warn", 80);
    after = params.get<int>("hp_warn");
    ++sample;
  }
};

struct Replay : tact::Module<Host, tact::Timer<120>, tact::Depends<Referee, Split>,
                             tact::OutPort<tact::FanoutControl, "EventRouteMask">>
{
  using Module::Module;
  Event events[4] = {{1, 100}, {2, 60}, {3, 40}, {4, 0}};
  int tick = 0;
  int count = 4;
  bool log = true;
  void run() override
  {
    if (tick >= count)
    {
      this->parent().request_stop();
      return;
    }
    getComponent<Referee>().replay(events[tick++]);
    send<"EventRouteMask">(tact::FanoutControl{log ? 3u : 1u});
    getComponent<Split>().run();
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

}  // namespace project_05_referee_station

#endif
