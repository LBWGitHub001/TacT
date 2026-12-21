#include "tact/core/data/topic.hpp"

using Empty = tact::Topic<"">;

int main()
{
  Empty topic{};
  (void)topic;
}
