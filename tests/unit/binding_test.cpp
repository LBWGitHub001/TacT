#include <stdexcept>

#include "gtest/gtest.h"
#include "tact/port/ports.hpp"

namespace {

struct Topic {};

/// 直接检查登记表，避免用已销毁的端口读写来判断注销是否成功。
struct Bank : tact::PortBank {
  using PortBank::validate_wires;
};

template <typename Port>
class BindingTest : public testing::Test {};

using Ports =
    testing::Types<tact::TypedInPort<int, Topic>, tact::TypedStrictOutPort<int, Topic>,
                   tact::TypedRequestPort<int, Topic>,
                   tact::TypedResponsePort<int, Topic>>;
TYPED_TEST_SUITE(BindingTest, Ports);

TYPED_TEST(BindingTest, DuplicateInOtherBankPreservesOriginalRegistration) {
  Bank first;
  Bank second;
  TypeParam occupied;
  occupied.bind(second);
  {
    TypeParam port;
    port.bind(first);
    EXPECT_THROW(port.bind(second), std::logic_error);
    EXPECT_THROW(first.validate_wires(), std::logic_error);
  }
  // 析构必须从原表注销，且不能误删第二张表已有的同向端口。
  EXPECT_NO_THROW(first.validate_wires());
  EXPECT_THROW(second.validate_wires(), std::logic_error);
}

TYPED_TEST(BindingTest, RepeatedBindIsLocalToOneBank) {
  Bank first;
  Bank second;
  TypeParam port;
  port.bind(first);
  EXPECT_NO_THROW(port.bind(first));
  EXPECT_THROW(port.bind(second), std::logic_error);
  EXPECT_NO_THROW(second.validate_wires());
}

TYPED_TEST(BindingTest, FailedFirstBindAllowsRetryInAnotherBank) {
  Bank first;
  Bank second;
  TypeParam occupied;
  occupied.bind(first);
  {
    TypeParam port;
    EXPECT_THROW(port.bind(first), std::logic_error);
    EXPECT_NO_THROW(port.bind(second));
    EXPECT_THROW(second.validate_wires(), std::logic_error);
  }
  EXPECT_NO_THROW(second.validate_wires());
}

}  // namespace
