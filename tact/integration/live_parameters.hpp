#ifndef TACT_INTEGRATION_LIVE_PARAMETERS_HPP
#define TACT_INTEGRATION_LIVE_PARAMETERS_HPP

#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <nlohmann/json.hpp>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>

#include "tact/core/memory/bus.hpp"

namespace tact {

/// 保存可调字段和参数组校验器。构造阶段完成注册，运行期间由一个线程处理消息。
class LiveParameters {
 public:
  using Json = nlohmann::json;

  /// 描述同一快照上允许修改的成员及其范围。
  /// @tparam P 参数快照类型，须可复制。
  template <typename P>
  class Fields {
   public:
    /// 注册成员。上下界包含在允许范围内。
    /// @param name 对外字段名。
    /// @param member 快照的成员指针。
    /// @param min 最小值。
    /// @param max 最大值。
    /// @throws std::logic_error 名称、成员或上下界无效，或者字段名重复。
    template <typename T>
    void Add(std::string name, T P::* member,
             T min = std::numeric_limits<T>::lowest(),
             T max = std::numeric_limits<T>::max()) {
      static_assert(std::is_arithmetic_v<T> && sizeof(T) <= sizeof(double));
      if (name.empty() || member == nullptr || min > max ||
          !std::isfinite(static_cast<long double>(min)) ||
          !std::isfinite(static_cast<long double>(max))) {
        throw std::logic_error("可调字段定义无效");
      }
      if (!setters_
               .emplace(
                   std::move(name),
                   [=](P& candidate, const Json& value, Json& actual) -> bool {
                     if constexpr (std::is_same_v<T, bool>) {
                       if (!value.is_boolean()) return false;
                       const bool v = value.get<bool>();
                       if (v < min || v > max) return false;
                       candidate.*member = v;
                     } else if constexpr (std::is_integral_v<T>) {
                       // 在转换前按有符号和无符号分支比较，防止截断或回绕。
                       if (value.is_number_unsigned()) {
                         const auto v = value.get<std::uint64_t>();
                         if (max < T{} || v > static_cast<std::uint64_t>(max) ||
                             (min > T{} &&
                              v < static_cast<std::uint64_t>(min))) {
                           return false;
                         }
                         candidate.*member = static_cast<T>(v);
                       } else if (value.is_number_integer()) {
                         const auto v = value.get<std::int64_t>();
                         if constexpr (std::is_signed_v<T>) {
                           if (v < min || v > max) return false;
                         } else {
                           if (v < 0 || static_cast<std::uint64_t>(v) < min ||
                               static_cast<std::uint64_t>(v) > max)
                             return false;
                         }
                         candidate.*member = static_cast<T>(v);
                       } else {
                         return false;
                       }
                     } else {
                       if (!value.is_number()) return false;
                       const double v = value.get<double>();
                       if (!std::isfinite(v) || v < min || v > max)
                         return false;
                       candidate.*member = static_cast<T>(v);
                     }
                     actual = candidate.*member;
                     return true;
                   })
               .second) {
        throw std::logic_error("可调字段名称重复");
      }
    }

   private:
    friend class LiveParameters;
    std::unordered_map<std::string, std::function<bool(P&, const Json&, Json&)>>
        setters_;
  };

  /// 绑定已由 ParaServer 初始化的总线。该注册表是运行期唯一写入者。
  /// @param group 参数组名。
  /// @param bus 初值位于时间戳 0 的总线，寿命需覆盖注册表的使用期。
  /// @param fields 可写成员。
  /// @param validate 可选的跨字段校验。
  /// @throws std::logic_error 参数组定义无效、初值缺失或总线已绑定。
  template <typename P, typename Topic>
  void Register(std::string group, GlobalBus<P, Topic>& bus, Fields<P> fields,
                std::function<bool(const P&)> validate = {}) {
    const void* address = &bus;
    if (group.empty() || fields.setters_.empty() || !bus.at(Timestamp{0}) ||
        groups_.count(group)) {
      throw std::logic_error("可调参数组定义无效或重复");
    }
    for (const auto& entry : groups_) {
      if (entry.second.address == address) {
        throw std::logic_error("同一总线只能注册一个参数组");
      }
    }
    groups_.emplace(
        std::move(group),
        Group{address,
              [&bus, fields = std::move(fields), validate = std::move(validate),
               revision = std::int64_t{0}](const std::string& name,
                                           const Json& value,
                                           Json& reply) mutable {
                const auto field = fields.setters_.find(name);
                if (field == fields.setters_.end()) {
                  reply["error"] = "unknown_field";
                  return;
                }
                P candidate = bus.value();
                Json actual;
                if (!field->second(candidate, value, actual) ||
                    (validate && !validate(candidate))) {
                  reply["error"] = "invalid_value";
                  return;
                }
                if (revision == std::numeric_limits<std::int64_t>::max()) {
                  reply["error"] = "revision_exhausted";
                  return;
                }
                bus.put(Timestamp{revision + 1}, std::move(candidate));
                reply["revision"] = ++revision;
                reply["value"] = std::move(actual);
                reply["ok"] = true;
              }});
  }

  /// 校验调参消息并提交整份快照。非调参消息返回空。
  /// @param request SDK 解码的消息。
  /// @return 带请求 ID 和结果的 JSON 回显。
  std::optional<Json> Apply(const Json& request) {
    if (!request.is_object() || !request.contains("cmd") ||
        request["cmd"] != "tact.param.set") {
      return std::nullopt;
    }
    Json reply = {{"cmd", "tact.param.result"}, {"ok", false}};
    for (const char* key : {"request_id", "group", "field"}) {
      if (request.contains(key) && request[key].is_string())
        reply[key] = request[key];
    }
    if (reply.size() != 5 || !request.contains("value")) {
      reply["error"] = "invalid_request";
      return reply;
    }
    const auto group = groups_.find(request["group"].get<std::string>());
    if (group == groups_.end()) {
      reply["error"] = "unknown_group";
      return reply;
    }
    group->second.apply(request["field"].get<std::string>(), request["value"],
                        reply);
    return reply;
  }

 private:
  struct Group {
    const void* address;
    std::function<void(const std::string&, const Json&, Json&)> apply;
  };
  std::unordered_map<std::string, Group> groups_;
};

}  // namespace tact

#endif  // TACT_INTEGRATION_LIVE_PARAMETERS_HPP
