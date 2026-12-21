#ifndef TACT_CORE_DIAG_POLICY_HPP
#define TACT_CORE_DIAG_POLICY_HPP

#ifndef TACT_DIAGNOSTICS_STRICT
#define TACT_DIAGNOSTICS_STRICT 0
#endif

#include "tact/core/diag/format.hpp"

namespace tact::diag
{

inline void warn(
  std::string_view code, std::string_view summary, std::string_view extra = {})
{
#if TACT_DIAGNOSTICS_STRICT
  fail(code, summary, extra);
#else
  (void)code;
  (void)summary;
  (void)extra;
#endif
}

}  // namespace tact::diag

#endif  // TACT_CORE_DIAG_POLICY_HPP
