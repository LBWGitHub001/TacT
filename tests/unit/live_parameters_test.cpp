#include "tact/integration/live_parameters.hpp"

#include <atomic>
#include <limits>
#include <thread>

#include "gtest/gtest.h"
#include "tact/memory/global_memory.hpp"

namespace {
struct Topic {};
struct Settings {
  int gain = 1;
  unsigned limit = 10;
  bool enabled = false;
  float scale = 1;
};

class LiveParametersTest : public testing::Test {
 protected:
  using Json = tact::LiveParameters::Json;

  void SetUp() override {
    memory.put(tact::Timestamp{0}, Settings{});
    tact::LiveParameters::Fields<Settings> fields;
    fields.Add("gain", &Settings::gain, -10, 10001);
    fields.Add("limit", &Settings::limit, 0u, 10001u);
    fields.Add("enabled", &Settings::enabled);
    fields.Add("scale", &Settings::scale, -1.0f, 2.0f);
    live.Register<Settings, Topic>(
        "test", memory, std::move(fields),
        [](const Settings& s) { return s.gain <= static_cast<int>(s.limit); });
  }

  Json Request(const char* field, Json value) {
    return {{"cmd", "tact.param.set"},
            {"request_id", "one"},
            {"group", "test"},
            {"field", field},
            {"value", std::move(value)}};
  }

  tact::GlobalMemory<Settings, Topic> memory{2};
  tact::LiveParameters live;
};

TEST_F(LiveParametersTest, RejectsMalformedOrUnregisteredRequests) {
  EXPECT_FALSE(live.Apply(Json::array()));
  EXPECT_FALSE(live.Apply({{"cmd", "other"}}));
  for (const char* key : {"request_id", "group", "field", "value"}) {
    auto request = Request("gain", 2);
    request.erase(key);
    auto reply = live.Apply(request);
    ASSERT_TRUE(reply);
    EXPECT_EQ((*reply)["error"], "invalid_request");
  }
  auto request = Request("gain", 2);
  request["group"] = "unknown";
  EXPECT_EQ(live.Apply(request)->at("error"), "unknown_group");
  EXPECT_EQ(live.Apply(Request("unknown", 2))->at("error"), "unknown_field");
  EXPECT_FALSE(memory.at(tact::Timestamp{1}));
}

TEST_F(LiveParametersTest, ChecksTypeRangeAndWholeSnapshot) {
  for (const auto& request :
       {Request("gain", true), Request("gain", 1.5), Request("gain", -11),
        Request("gain", 11),
        Request("gain", std::numeric_limits<unsigned long long>::max()),
        Request("limit", -1), Request("limit", 0), Request("enabled", 1),
        Request("scale", 2.1),
        Request("scale", std::numeric_limits<double>::infinity()),
        Request("scale", std::numeric_limits<double>::quiet_NaN())}) {
    EXPECT_EQ(live.Apply(request)->at("error"), "invalid_value");
  }
  EXPECT_TRUE(memory.at(tact::Timestamp{0}));
  EXPECT_FALSE(memory.at(tact::Timestamp{1}));
  EXPECT_EQ(memory.value().gain, 1);
  EXPECT_EQ(live.Apply(Request("gain", -10))->at("revision"), 1);
  EXPECT_EQ(live.Apply(Request("gain", 10))->at("revision"), 2);
  EXPECT_EQ(live.Apply(Request("enabled", true))->at("value"), true);
  EXPECT_EQ(live.Apply(Request("scale", 2))->at("value"), 2.0);
  EXPECT_EQ(memory.value().gain, 10);
  EXPECT_EQ(memory.value().limit, 10);
}

TEST_F(LiveParametersTest, RejectsDuplicateGroupFieldAndBus) {
  tact::LiveParameters::Fields<Settings> fields;
  fields.Add("gain", &Settings::gain);
  EXPECT_THROW(fields.Add("gain", &Settings::gain), std::logic_error);
  EXPECT_THROW(live.Register("test", memory, fields), std::logic_error);
  EXPECT_THROW(live.Register("duplicate", memory, fields), std::logic_error);
}

TEST_F(LiveParametersTest, ConcurrentReadersRetainCoherentSnapshots) {
  const auto initial = memory.at(tact::Timestamp{0});
  ASSERT_TRUE(initial);
  ASSERT_EQ(live.Apply(Request("limit", 10001))->at("ok"), true);

  std::atomic<int> ready{0};
  std::atomic<bool> failed{false};
  auto read = [&] {
    ++ready;
    while (ready.load() < 3) std::this_thread::yield();
    int last = 0;
    for (int i = 0; i < 10000; ++i) {
      const auto& value = memory.value();
      if (value.gain < last || value.limit != 10001 || value.scale != 1 ||
          value.enabled || value.gain > 10000) {
        failed = true;
      }
      last = value.gain;
    }
  };
  std::thread first(read);
  std::thread second(read);
  ++ready;
  while (ready.load() < 3) std::this_thread::yield();
  for (int i = 1; i <= 10000; ++i) {
    const auto reply = live.Apply(Request("gain", i));
    if (!reply || (*reply)["revision"] != i + 1) failed = true;
  }
  first.join();
  second.join();
  EXPECT_FALSE(failed);
  EXPECT_EQ(memory.value().gain, 10000);
  EXPECT_EQ((*initial)->gain, 1);
}
}  // namespace
