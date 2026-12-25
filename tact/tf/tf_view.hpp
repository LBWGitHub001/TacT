#ifndef TACT_TF_TF_VIEW_HPP
#define TACT_TF_TF_VIEW_HPP

#include <cstddef>
#include <tuple>
#include <utility>

#include "tact/core/data/timestamp.hpp"
#include "tact/core/diag/format.hpp"
#include "tact/core/memory/memory_bank.hpp"
#include "tact/core/plugin/iplugin.hpp"
#include "tact/tf/tf_graph.hpp"
#include "tact/tf/tf_memory.hpp"
#include "tact/tf/transform.hpp"

namespace tact::tf
{

/// 调用端坐标系查询视图。
/// 在 init(bank) 阶段一次性绑定图中所有边的 ReadOnly 句柄；
/// 运行期按编译期预计算路径懒求解多跳变换与自动求逆，全程零堆分配。
template <typename Graph>
class TfView;

template <typename... Edges>
class TfView<TfGraph<Edges...>>
{
 public:
  using graph_type = TfGraph<Edges...>;

  TfView() = default;

  /// 绑定图中所有边的 ReadOnly 句柄。
  void init(GlobalMemoryBank & bank)
  {
    readers_ = std::make_tuple(transform_reader<Edges>(bank)...);
    bound_ = true;
  }

  /// 供 `InitBus` 绑定（无 StructView 记账）。
  void bind_from(GlobalMemoryBank & bank)
  {
    init(bank);
  }

  /// 供 `initTransform(tf_view)` / `InitBus(tf_view)` 绑定并自动向 StructView 登记所有边的读取关系。
  void bind_from(GlobalMemoryBank & bank, IPlugin & client)
  {
    init(bank);
    (plugin_detail::note_bus(
       client, plugin_detail::kBusTransform, typeid(Transform), typeid(Edges), true, false),
     ...);
  }

  bool bound() const noexcept { return bound_; }

  /// 按时间戳 t 查询 T_{To <- From}（将 From 系下的点变换至 To 系）。
  template <typename From, typename To>
  LookupResult lookup(Timestamp t) const
  {
    if (!bound_) {
      diag::fail(diag::E4009, "TfView 尚未初始化");
    }
    constexpr auto plan = graph_type::template find_path<From, To>();
    if constexpr (plan.length == 0) {
      return LookupResult{TfStatus::Ok, Transform::identity()};
    } else {
      return eval_path<plan>(
        [t](const auto & reader) { return reader.lookup(t); },
        std::make_index_sequence<plan.length>{});
    }
  }

  /// 查询最新 T_{To <- From}（多动态边存在跨边时间偏移，精确对齐请使用 lookup(t)）。
  template <typename From, typename To>
  LookupResult latest() const
  {
    if (!bound_) {
      diag::fail(diag::E4009, "TfView 尚未初始化");
    }
    constexpr auto plan = graph_type::template find_path<From, To>();
    if constexpr (plan.length == 0) {
      return LookupResult{TfStatus::Ok, Transform::identity()};
    } else {
      return eval_path<plan>(
        [](const auto & reader) { return reader.latest(); },
        std::make_index_sequence<plan.length>{});
    }
  }

 private:
  template <auto Plan, typename FetchFn, std::size_t... Is>
  LookupResult eval_path(FetchFn && fetch, std::index_sequence<Is...>) const
  {
    Transform acc = Transform::identity();
    TfStatus status = TfStatus::Ok;

    // 路径按 From -> ... -> To 排列：
    // 若第 k 跳从 cur -> next，则该跳变换为 T_{next <- cur}，
    // 累乘公式为 T_{next <- From} = T_{next <- cur} * T_{cur <- From}，即 step_tf.compose(acc)。
    auto apply_step = [&]<std::size_t StepIdx>() -> bool {
      constexpr detail::PathStep step = Plan.steps[StepIdx];
      LookupResult res = fetch(std::get<step.edge_index>(readers_));
      if (!res) {
        status = res.status;
        return false;
      }
      const Transform step_tf = step.invert ? res.value.inverse() : res.value;
      acc = step_tf.compose(acc);
      return true;
    };

    (apply_step.template operator()<Is>() && ...);
    if (status != TfStatus::Ok) {
      return LookupResult{status, Transform::identity()};
    }
    return LookupResult{TfStatus::Ok, acc};
  }

  std::tuple<typename TransformBus<Edges>::ReadOnly...> readers_{};
  bool bound_ = false;
};

}  // namespace tact::tf

#endif  // TACT_TF_TF_VIEW_HPP
