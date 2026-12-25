#include "tact/component/config_path.hpp"

#include <string>
#include <vector>

#include "gtest/gtest.h"

namespace
{

std::vector<char *> argv_from(std::vector<std::string> & args)
{
  std::vector<char *> argv;
  argv.reserve(args.size());
  for (auto & arg : args) {
    argv.push_back(arg.data());
  }
  return argv;
}

}  // namespace

TEST(ConfigPath, DefaultWhenNoOperand)
{
  std::vector<std::string> args = {"app"};
  auto argv = argv_from(args);
  EXPECT_EQ(tact::config_path(static_cast<int>(argv.size()), argv.data(), "cfg.yaml"), "cfg.yaml");
}

TEST(ConfigPath, FirstNonOptionIsPath)
{
  std::vector<std::string> args = {"app", "--info", "configs/a.yaml"};
  auto argv = argv_from(args);
  EXPECT_EQ(
    tact::config_path(static_cast<int>(argv.size()), argv.data(), "cfg.yaml"), "configs/a.yaml");
}

TEST(ConfigPath, MultipleOperandsReturnsFirst)
{
  std::vector<std::string> args = {"app", "configs/first.yaml", "configs/second.yaml"};
  auto argv = argv_from(args);
  EXPECT_EQ(
    tact::config_path(static_cast<int>(argv.size()), argv.data(), "cfg.yaml"),
    "configs/first.yaml");
}

TEST(ConfigPath, HelpReturnsEmpty)
{
  std::vector<std::string> args = {"app", "-h"};
  auto argv = argv_from(args);
  EXPECT_TRUE(tact::config_path(static_cast<int>(argv.size()), argv.data(), "cfg.yaml").empty());
}

TEST(ConfigPath, MissingRequiredPathReturnsEmpty)
{
  std::vector<std::string> args = {"app"};
  auto argv = argv_from(args);
  EXPECT_TRUE(tact::config_path(static_cast<int>(argv.size()), argv.data(), "").empty());
}
