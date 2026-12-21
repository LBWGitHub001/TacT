#ifndef TACT_CORE_DIAG_FORMAT_HPP
#define TACT_CORE_DIAG_FORMAT_HPP

#include <stdexcept>
#include <string>
#include <string_view>

#include "tact/core/diag/codes.hpp"

namespace tact::diag
{

/// 运行期诊断文本：`[TACT-E4009] 摘要: 细节`
inline std::string format(
  std::string_view code, std::string_view summary, std::string_view extra = {})
{
  std::string text;
  text.reserve(code.size() + summary.size() + extra.size() + 8);
  text.push_back('[');
  text.append(code);
  text.append("] ");
  text.append(summary);
  if (!extra.empty()) {
    text.append(": ");
    text.append(extra);
  }
  return text;
}

[[noreturn]] inline void fail(
  std::string_view code, std::string_view summary, std::string_view extra = {})
{
  throw std::logic_error(format(code, summary, extra));
}

[[noreturn]] inline void fail_runtime(
  std::string_view code, std::string_view summary, std::string_view extra = {})
{
  throw std::runtime_error(format(code, summary, extra));
}

template <typename Ptr>
Ptr & require_bound(Ptr * ptr, std::string_view summary)
{
  if (ptr == nullptr) {
    fail(E4009, summary);
  }
  return *ptr;
}

}  // namespace tact::diag

#endif  // TACT_CORE_DIAG_FORMAT_HPP
