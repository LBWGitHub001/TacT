#include <gtest/gtest.h>

#include "tact/tact.hpp"

TEST(ConsumeStatsTest, ConsumeUpdatesDistinctCountsAndSkips)
{
  tact::Application<> app;
  tact::OutPort<int, "StatStream"> out;
  tact::InPort<int, "StatStream"> in;
  out.bind(app);
  in.bind(app);

  out.send(1);
  EXPECT_TRUE(static_cast<bool>(in.consume_handle()));
  EXPECT_FALSE(static_cast<bool>(in.consume_handle()));

  // 发布 3 次（2、3、4），再 consume 一次：跳过 2 次更新。
  out.send(2);
  out.send(3);
  out.send(4);
  auto h = in.consume_handle();
  ASSERT_TRUE(static_cast<bool>(h));
  EXPECT_EQ(*h, 4);

  EXPECT_EQ(in.stats().consume_count.load(), 2u);
  EXPECT_EQ(in.stats().skip_count.load(), 2u);
}
