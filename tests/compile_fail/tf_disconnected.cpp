#include "tact/tf/tf_graph.hpp"

struct A {};
struct B {};
struct C {};
struct D {};

using ForestGraph = tact::tf::TfGraph<
  tact::tf::StaticEdge<A, B>,
  tact::tf::StaticEdge<C, D>>;

int main()
{
  constexpr auto plan = ForestGraph::find_path<A, D>();
  (void)plan;
  return 0;
}
