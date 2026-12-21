#ifndef TACT_VERSION_HPP
#define TACT_VERSION_HPP

namespace tact
{
namespace version
{

inline constexpr int major = 2;
inline constexpr int minor = 0;
inline constexpr int patch = 0;
inline constexpr const char * string = "2.0.0";

/// @return 当前版本是否不低于给定三元组
constexpr bool at_least(int maj, int min, int pat)
{
  if (major != maj) {
    return major > maj;
  }
  if (minor != min) {
    return minor > min;
  }
  return patch >= pat;
}

}  // namespace version
}  // namespace tact

#endif  // TACT_VERSION_HPP
