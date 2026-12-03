#include <string>

#include "framework/port/ports.hpp"
#include "gtest/gtest.h"

namespace
{

struct TopicA {};
struct TopicB {};

TEST(Port, OneToOneAutoBind)
{
  refactor::OutPort<int, TopicA> out;
  refactor::InPort<int, TopicA> in;
  EXPECT_EQ(in.get(), nullptr);
  out.send(7);
  ASSERT_NE(in.get(), nullptr);
  EXPECT_EQ(*in.get(), 7);
  EXPECT_EQ(in.generation(), 1u);
  out.send(8);
  EXPECT_EQ(*in.get(), 8);
  EXPECT_EQ(in.generation(), 2u);
}

TEST(Port, OverwriteKeepsLatest)
{
  refactor::OutPort<int, TopicA> out;
  refactor::InPort<int, TopicA> in;
  out.send(1);
  out.send(2);
  out.send(3);
  ASSERT_NE(in.get(), nullptr);
  EXPECT_EQ(*in.get(), 3);
  EXPECT_EQ(in.generation(), 3u);
}

TEST(Port, GetEmptyWhenUnpaired)
{
  refactor::InPort<int, TopicA> in;
  EXPECT_EQ(in.get(), nullptr);
}

TEST(Port, InThenOutStillBinds)
{
  refactor::InPort<int, TopicA> in;
  EXPECT_EQ(in.get(), nullptr);
  refactor::OutPort<int, TopicA> out;
  out.send(3);
  ASSERT_NE(in.get(), nullptr);
  EXPECT_EQ(*in.get(), 3);
}

TEST(Port, TwoTopicsDoNotMix)
{
  refactor::OutPort<int, TopicA> out_a;
  refactor::InPort<int, TopicA> in_a;
  refactor::OutPort<int, TopicB> out_b;
  refactor::InPort<int, TopicB> in_b;
  out_a.send(1);
  out_b.send(2);
  EXPECT_EQ(*in_a.get(), 1);
  EXPECT_EQ(*in_b.get(), 2);
}

TEST(Port, DuplicateOutThrows)
{
  refactor::OutPort<int, TopicA> out;
  EXPECT_THROW((refactor::OutPort<int, TopicA>{}), std::logic_error);
}

TEST(Port, DuplicateInThrows)
{
  refactor::InPort<int, TopicA> in;
  EXPECT_THROW((refactor::InPort<int, TopicA>{}), std::logic_error);
}

TEST(Port, DestroyUnregisters)
{
  {
    refactor::OutPort<int, TopicA> out;
    refactor::InPort<int, TopicA> in;
    out.send(1);
  }
  refactor::OutPort<int, TopicA> out2;
  refactor::InPort<int, TopicA> in2;
  out2.send(9);
  EXPECT_EQ(*in2.get(), 9);
}

}  // namespace
