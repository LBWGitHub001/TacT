#include "caller_module.hpp"

#include <cstdio>

#include "application.hpp"

namespace server_app
{

CallerModule::CallerModule(Application & parent) : Base(parent) {}

void CallerModule::run()
{
  if (const Reply * reply = take<"DoubleResponse">())
  {
    last_n.store(reply->n);
    last_value.store(reply->value);
    count.fetch_add(1);
    std::printf("n=%d value=%d\n", reply->n, reply->value);
  }
  if (sent < kQueryCount) {
    deliver<"DoubleRequest">(Query{sent});
    ++sent;
  }
}

}  // namespace server_app
