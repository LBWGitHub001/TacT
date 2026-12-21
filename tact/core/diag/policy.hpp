#ifndef TACT_CORE_DIAG_POLICY_HPP
#define TACT_CORE_DIAG_POLICY_HPP

#include <chrono>
#include <cstdio>
#include <string>
#include <unordered_set>

#include "tact/core/diag/format.hpp"

namespace tact::diag
{
/// Configure before init(). Empty escalation set means all warnings in STRICT.
struct Policy
{
  std::unordered_set<std::string> escalate;
  std::unordered_set<std::string> suppress;
  std::size_t max_threads = 0;
  std::chrono::nanoseconds min_period{};
  std::chrono::nanoseconds run_budget{};
  std::chrono::nanoseconds delivery_budget{};
  std::chrono::nanoseconds shutdown_budget{};
  double max_skip_ratio = 1.0;
  std::size_t min_consumes = 10;
};

inline void warn(const Policy & policy, std::string_view code,
                 std::string_view summary, std::string_view extra = {})
{
#if !defined(TACT_DIAGNOSTICS_OFF)
  const std::string key(code);
  if (policy.suppress.contains(key)) return;
#if defined(TACT_DIAGNOSTICS_STRICT) && TACT_DIAGNOSTICS_STRICT
  if (policy.escalate.empty() || policy.escalate.contains(key)) {
    fail(code, summary, extra);
  }
#endif
  std::fprintf(stderr, "%s\n", format(code, summary, extra).c_str());
#else
  (void)policy;
  (void)code;
  (void)summary;
  (void)extra;
#endif
}

inline void warn(std::string_view code, std::string_view summary, std::string_view extra = {})
{
  warn(Policy{}, code, summary, extra);
}
}  // namespace tact::diag
#endif
