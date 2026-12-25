#ifndef TACT_PROJECTS_02_ENERGY_RUNE_MODULES_STATION_HPP
#define TACT_PROJECTS_02_ENERGY_RUNE_MODULES_STATION_HPP

#include <atomic>
#include <cstddef>
#include <iostream>
#include <utility>

#include "../methods/predict.hpp"
#include "../methods/pulse.hpp"
#include "../types.hpp"

namespace project_02_energy_rune
{

struct SmallSource : tact::Device<Host, tact::OutPort<Face, "SmallFace">>
{
  using Device::Device;
  int published = 0;
  void replay(Face face)
  {
    ++published;
    send<"SmallFace">(std::move(face));
  }
};

struct LargeSource : tact::Device<Host, tact::OutPort<Face, "LargeFace">>
{
  using Device::Device;
  int published = 0;
  void replay(Face face)
  {
    ++published;
    send<"LargeFace">(std::move(face));
  }
};

using Select =
    tact::DataSelector<Host, Face, "SelectedFace", "RuneSelection", "SmallFace", "LargeFace">;

struct Predictor;
struct Window : tact::Process<Predictor>
{
  using Process::Process;
  int compute(const Face & face, bool large) const { return predict_window(face.speed, large); }
};

struct Predictor : tact::Module<Host, tact::Listen<"SelectedFace">, tact::InPort<Face, "SelectedFace">,
                                tact::OutPort<Hit, "HitWindow">>
{
  using Module::Module;
  Window window{*this};
  tact::GlobalRead<int, "RuneMode"> mode;
  int predicted = 0;
  void init() override { InitBus(mode); }
  void run() override
  {
    const Face * face = get<"SelectedFace">();
    if (!face) return;
    const int * m = mode.latest();
    const bool large = m != nullptr && *m != 0;
    ++predicted;
    send<"HitWindow">(Hit{face->id, window.compute(*face, large)});
  }
};

struct PairTrigger : tact::Signal
{
  std::atomic<int> pulses{0};
  void pulse()
  {
    if ((pulses.fetch_add(1, std::memory_order_relaxed) + 1) % 2 == 0) notify();
  }
};

struct Striker : tact::Module<Host, PairTrigger, tact::InPort<Hit, "HitWindow">,
                              tact::ResponsePort<Hit, "ActivatePulse">>
{
  using Module::Module;
  int hits = 0;
  int last_window = 0;
  int limit = 6;
  void run() override
  {
    const Hit * hit = get<"HitWindow">();
    if (!hit || !activation_ready(hit->window, hits)) return;
    last_window = hit->window;
    ++hits;
    deliver<"ActivatePulse">(Hit{hit->id, hit->window});
    std::cout << "hit id=" << hit->id << " window=" << hit->window << " hits=" << hits << std::endl;
    if (hits >= limit) this->parent().request_stop();
  }
};

struct Activator : tact::Module<Host, tact::Listen<"ActivatePulse">,
                                tact::RequestPort<Hit, "ActivatePulse">>
{
  using Module::Module;
  int activations = 0;
  int last = 0;
  void run() override
  {
    const Hit * hit = take<"ActivatePulse">();
    if (!hit) return;
    last = hit->window;
    ++activations;
  }
};

struct Driver : tact::Module<Host, tact::Timer<120>,
                             tact::Depends<SmallSource, LargeSource, Select, Striker>,
                             tact::OutPort<tact::SelectorControl, "RuneSelection">>
{
  using Module::Module;
  tact::GlobalWrite<int, "RuneMode"> mode;
  int tick = 0;
  int limit = 8;
  bool large = false;
  void init() override { InitBus(mode); }
  void run() override
  {
    if (tick >= limit)
    {
      this->parent().request_stop();
      return;
    }
    mode.put(tact::Timestamp{tick}, large ? 1 : 0);
    getComponent<SmallSource>().replay({10 + tick, 6});
    getComponent<LargeSource>().replay({20 + tick, 16});
    send<"RuneSelection">(tact::SelectorControl{large ? std::size_t{1} : std::size_t{0}});
    getComponent<Select>().run();
    getComponent<Striker>().pulse();
    getComponent<Striker>().pulse();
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

}  // namespace project_02_energy_rune

#endif
