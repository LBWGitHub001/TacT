#ifndef TACT_TF_TF_GRAPH_HPP
#define TACT_TF_TF_GRAPH_HPP

#include <array>
#include <cstddef>
#include <tuple>
#include <type_traits>

namespace tact::tf
{

/// 静态外参边：单份存储，任意时间戳有效。
/// 约定存储 T_{Parent <- Child}（将 Child 系下的点变换至 Parent 系）。
template <typename ParentFrame, typename ChildFrame>
struct StaticEdge
{
  using parent_frame = ParentFrame;
  using child_frame = ChildFrame;
  static constexpr bool is_static = true;
  static constexpr std::size_t capacity = 1;
};

/// 动态位姿边：定长环形缓冲区按时间戳插值，严格禁止外推。
/// 约定存储 T_{Parent <- Child}（将 Child 系下的点变换至 Parent 系）。
template <typename ParentFrame, typename ChildFrame, std::size_t Capacity = 64>
struct DynamicEdge
{
  static_assert(Capacity >= 1, "DynamicEdge capacity must be at least 1");

  using parent_frame = ParentFrame;
  using child_frame = ChildFrame;
  static constexpr bool is_static = false;
  static constexpr std::size_t capacity = Capacity;
};

namespace detail
{

template <typename... Ts>
struct TypeList {};

template <typename T, typename List>
struct Contains;

template <typename T, typename... Ts>
struct Contains<T, TypeList<Ts...>> : std::bool_constant<(std::is_same_v<T, Ts> || ...)> {};

template <typename T, typename List>
struct AppendUnique;

template <typename T, typename... Ts>
struct AppendUnique<T, TypeList<Ts...>>
{
  using type = std::conditional_t<
    Contains<T, TypeList<Ts...>>::value,
    TypeList<Ts...>,
    TypeList<Ts..., T>>;
};

template <typename List, typename... Edges>
struct CollectFrames;

template <typename List>
struct CollectFrames<List>
{
  using type = List;
};

template <typename List, typename Edge, typename... Rest>
struct CollectFrames<List, Edge, Rest...>
{
  using with_parent = typename AppendUnique<typename Edge::parent_frame, List>::type;
  using with_both = typename AppendUnique<typename Edge::child_frame, with_parent>::type;
  using type = typename CollectFrames<with_both, Rest...>::type;
};

template <typename T, typename List>
struct IndexOf;

template <typename T>
struct IndexOf<T, TypeList<>>
{
  static constexpr std::size_t value = static_cast<std::size_t>(-1);
};

template <typename T, typename Head, typename... Tail>
struct IndexOf<T, TypeList<Head, Tail...>>
{
  static constexpr std::size_t rest = IndexOf<T, TypeList<Tail...>>::value;
  static constexpr std::size_t value =
    std::is_same_v<T, Head> ? 0 : (rest == static_cast<std::size_t>(-1) ? rest : rest + 1);
};

template <typename List>
struct ListSize;

template <typename... Ts>
struct ListSize<TypeList<Ts...>> : std::integral_constant<std::size_t, sizeof...(Ts)> {};

struct EdgeDesc
{
  std::size_t parent = 0;
  std::size_t child = 0;
};

struct PathStep
{
  std::size_t edge_index = 0;
  /// false: 沿 Child -> Parent 方向取边（直接用 T_{Parent <- Child}）
  /// true:  沿 Parent -> Child 方向取边（调用端懒求逆 T_{Parent <- Child}^{-1}）
  bool invert = false;
};

template <std::size_t MaxHops>
struct PathPlan
{
  bool found = false;
  std::size_t length = 0;
  std::array<PathStep, MaxHops> steps{};
};

template <std::size_t NumEdges>
consteval bool has_self_loop(const std::array<EdgeDesc, NumEdges> & edges)
{
  for (std::size_t i = 0; i < NumEdges; ++i) {
    if (edges[i].parent == edges[i].child) {
      return true;
    }
  }
  return false;
}

template <std::size_t NumEdges>
consteval bool has_duplicate_edge(const std::array<EdgeDesc, NumEdges> & edges)
{
  for (std::size_t i = 0; i < NumEdges; ++i) {
    for (std::size_t j = i + 1; j < NumEdges; ++j) {
      const bool same_dir = (edges[i].parent == edges[j].parent && edges[i].child == edges[j].child);
      const bool opp_dir = (edges[i].parent == edges[j].child && edges[i].child == edges[j].parent);
      if (same_dir || opp_dir) {
        return true;
      }
    }
  }
  return false;
}

template <std::size_t NumFrames, std::size_t NumEdges>
consteval bool has_cycle_or_multipath(const std::array<EdgeDesc, NumEdges> & edges)
{
  std::array<std::size_t, NumFrames> parent{};
  for (std::size_t i = 0; i < NumFrames; ++i) {
    parent[i] = i;
  }
  auto find_root = [&](std::size_t x) {
    while (parent[x] != x) {
      x = parent[x];
    }
    return x;
  };
  for (std::size_t i = 0; i < NumEdges; ++i) {
    const std::size_t ra = find_root(edges[i].parent);
    const std::size_t rb = find_root(edges[i].child);
    if (ra == rb) {
      return true;
    }
    parent[ra] = rb;
  }
  return false;
}

template <std::size_t NumFrames, std::size_t NumEdges>
consteval PathPlan<NumEdges> compute_path(
  const std::array<EdgeDesc, NumEdges> & edges,
  std::size_t from,
  std::size_t to)
{
  PathPlan<NumEdges> plan{};
  if (from == to) {
    plan.found = true;
    plan.length = 0;
    return plan;
  }

  std::array<bool, NumFrames> visited{};
  std::array<std::size_t, NumFrames> prev_node{};
  std::array<std::size_t, NumFrames> prev_edge{};
  std::array<bool, NumFrames> prev_invert{};
  std::array<std::size_t, NumFrames> queue{};

  std::size_t q_head = 0;
  std::size_t q_tail = 0;
  visited[from] = true;
  queue[q_tail++] = from;

  bool reached = false;
  while (q_head < q_tail) {
    const std::size_t cur = queue[q_head++];
    if (cur == to) {
      reached = true;
      break;
    }
    for (std::size_t e = 0; e < NumEdges; ++e) {
      std::size_t next = static_cast<std::size_t>(-1);
      bool inv = false;
      if (edges[e].child == cur) {
        // 沿 Child -> Parent 移动：点从 Child 变到 Parent，直接使用 T_{Parent <- Child}
        next = edges[e].parent;
        inv = false;
      } else if (edges[e].parent == cur) {
        // 沿 Parent -> Child 移动：点从 Parent 变到 Child，需要求逆 T_{Parent <- Child}^{-1}
        next = edges[e].child;
        inv = true;
      } else {
        continue;
      }
      if (!visited[next]) {
        visited[next] = true;
        prev_node[next] = cur;
        prev_edge[next] = e;
        prev_invert[next] = inv;
        queue[q_tail++] = next;
      }
    }
  }

  if (!reached) {
    return plan;
  }

  // 回溯路径（从 to 回到 from），再反转为 from -> to 顺序
  std::array<PathStep, NumEdges> rev{};
  std::size_t len = 0;
  std::size_t cur = to;
  while (cur != from) {
    rev[len++] = PathStep{prev_edge[cur], prev_invert[cur]};
    cur = prev_node[cur];
  }
  plan.found = true;
  plan.length = len;
  for (std::size_t i = 0; i < len; ++i) {
    plan.steps[i] = rev[len - 1 - i];
  }
  return plan;
}

}  // namespace detail

/// 编译期固定坐标系拓扑图。
/// 在编译期禁止自环、重复边、环路与多径歧义，并为任意连通帧对预计算唯一路径。
template <typename... Edges>
struct TfGraph
{
  static_assert(sizeof...(Edges) > 0, "TfGraph requires at least one edge");

  using edge_tuple = std::tuple<Edges...>;
  using frame_list = typename detail::CollectFrames<detail::TypeList<>, Edges...>::type;

  static constexpr std::size_t num_edges = sizeof...(Edges);
  static constexpr std::size_t num_frames = detail::ListSize<frame_list>::value;

  template <typename Frame>
  static constexpr bool has_frame = detail::Contains<Frame, frame_list>::value;

  template <typename Frame>
  static constexpr std::size_t frame_id = detail::IndexOf<Frame, frame_list>::value;

  static constexpr std::array<detail::EdgeDesc, num_edges> edge_table = {{
    detail::EdgeDesc{frame_id<typename Edges::parent_frame>, frame_id<typename Edges::child_frame>}...
  }};

  static_assert(!detail::has_self_loop(edge_table), "TF graph contains a self-loop edge");
  static_assert(!detail::has_duplicate_edge(edge_table), "TF graph contains duplicate edges between the same frames");
  static_assert(
    !detail::has_cycle_or_multipath<num_frames>(edge_table),
    "TF graph contains a cycle or multiple paths between frames");

  template <typename From, typename To>
  static consteval detail::PathPlan<num_edges> find_path()
  {
    static_assert(has_frame<From>, "Source frame is not registered in TfGraph");
    static_assert(has_frame<To>, "Target frame is not registered in TfGraph");
    constexpr auto plan = detail::compute_path<num_frames>(edge_table, frame_id<From>, frame_id<To>);
    static_assert(plan.found, "No path between Source and Target frames in TfGraph");
    return plan;
  }
};

}  // namespace tact::tf

#endif  // TACT_TF_TF_GRAPH_HPP
