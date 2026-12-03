#include "chain_loop.hpp"

#include "application.hpp"

namespace continue_app
{

ChainLoop::ChainLoop(Application & app) : app_(app) {}

ChainLoop::~ChainLoop()
{
  request_stop();
  join();
}

void ChainLoop::start()
{
  th_ = std::thread([this] {
    while (!stop_.load()) {
      app_.detector.wait();
      if (stop_.load()) {
        break;
      }
      app_.chain_in_flight.fetch_add(1);
      app_.detector.run();
      app_.solver.run();
      app_.aimer.run();
      app_.chain_in_flight.fetch_sub(1);

      chains.fetch_add(1);
      if (app_.aimer.last_sent_frame.load() != app_.detector.last_frame.load()) {
        torn.fetch_add(1);
      }
    }
  });
}

void ChainLoop::request_stop()
{
  stop_.store(true);
  app_.detector.request_stop();
}

void ChainLoop::join()
{
  if (th_.joinable()) {
    th_.join();
  }
}

}  // namespace continue_app
