#ifndef TACT_EXAMPLES_LEARN_04_THREADS_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_04_THREADS_APPLICATION_HPP

#include <iostream>
#include <thread>

#include "tact/tact.hpp"

namespace learn_04_threads
{
using Host = tact::Application<>;

struct Frame
{
  int id;
  int pixel;
};

struct Command
{
  int id;
  int offset;
};

inline int offset_of(int pixel) { return pixel - 320; }

struct Source : tact::Module<Host, tact::Timer<200>, tact::OutPort<Frame, "RawFrame">>
{
  using Module::Module;
  int next = 42;
  int limit = 10;
  void run() override
  {
    if (next >= 42 + limit) return;
    send<"RawFrame">(Frame{next, 327});
    std::cout << "role=source id=" << next << " thread=" << std::this_thread::get_id() << std::endl;
    ++next;
  }
};

struct Calibrator : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">,
                                 tact::OutPort<Command, "AimCommand">>
{
  using Module::Module;
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame) return;
    send<"AimCommand">(Command{frame->id, offset_of(frame->pixel)});
    std::cout << "role=calibrator id=" << frame->id << " thread=" << std::this_thread::get_id()
              << std::endl;
  }
};

struct Sink : tact::Module<Host, tact::Listen<"AimCommand">, tact::InPort<Command, "AimCommand">>
{
  using Module::Module;
  int last = 0;
  int received = 0;
  int limit = 10;
  void run() override
  {
    const Command * cmd = get<"AimCommand">();
    if (!cmd) return;
    last = cmd->offset;
    ++received;
    std::cout << "role=sink id=" << cmd->id << " offset=" << cmd->offset
              << " thread=" << std::this_thread::get_id() << std::endl;
    if (received >= limit) this->parent().request_stop();
  }
};

using ModuleApp = tact::Application<Source, Calibrator, Sink>;

struct Detector;
struct Correct : tact::Process<Detector>
{
  using Process::Process;
  int apply(int pixel) const { return offset_of(pixel); }
};

struct Detector : tact::Module<Host, tact::Listen<"RawFrame">, tact::InPort<Frame, "RawFrame">,
                               tact::OutPort<Command, "AimCommand">>
{
  using Module::Module;
  Correct correct{*this};
  void run() override
  {
    const Frame * frame = get<"RawFrame">();
    if (!frame) return;
    const int offset = correct.apply(frame->pixel);
    send<"AimCommand">(Command{frame->id, offset});
    std::cout << "role=process id=" << frame->id << " offset=" << offset
              << " thread=" << std::this_thread::get_id() << std::endl;
  }
};

struct Replay : tact::Module<Host, tact::Timer<200>, tact::OutPort<Frame, "RawFrame">>
{
  using Module::Module;
  int next = 42;
  int limit = 10;
  void run() override
  {
    if (next >= 42 + limit) return;
    send<"RawFrame">(Frame{next, 327});
    ++next;
  }
};

using ProcessApp = tact::Application<Replay, Detector, Sink>;
using Application = ModuleApp;

}  // namespace learn_04_threads

#endif
