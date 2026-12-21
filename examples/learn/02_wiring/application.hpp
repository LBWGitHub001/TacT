#ifndef TACT_EXAMPLES_LEARN_02_WIRING_APPLICATION_HPP
#define TACT_EXAMPLES_LEARN_02_WIRING_APPLICATION_HPP

#include <atomic>
#include <iostream>
#include <thread>

#include "tact/tact.hpp"

namespace learn_02_wiring
{
using Host = tact::Application<>;
inline std::atomic<int> g_construct_order{0};

/// 从 7 开始逐拍递增。
struct Source : tact::Module<Host, tact::Timer<1000>, tact::OutPort<int, "RawSample">>
{
  using Module::Module;
  int sample = 7;
  int constructed = 0;
  explicit Source(Host & host) : Module(host)
  {
    constructed = ++g_construct_order;
    std::cout << "construct Source order=" << constructed << std::endl;
  }
  void run() override { send<"RawSample">(sample++); }
};

/// 只在有数据时更新结果。
struct Receiver : tact::Module<Host, tact::Listen<"RawSample">, tact::InPort<int, "RawSample">>
{
  using Module::Module;
  int result = -1;
  int limit = 10;
  int constructed = 0;
  explicit Receiver(Host & host) : Module(host)
  {
    constructed = ++g_construct_order;
    std::cout << "construct Receiver order=" << constructed << std::endl;
  }
  void run() override
  {
    const auto * input = get<"RawSample">();
    if (!input) return;
    result = *input;
    std::cout << "sample=" << result << " thread=" << std::this_thread::get_id() << std::endl;
    if (result >= 6 + limit) this->parent().request_stop();
  }
};

/// 刻意先写接收端。框架按 RawSample 的流向先构造 Source。
using Application = tact::Application<Receiver, Source>;

}  // namespace learn_02_wiring

#endif
