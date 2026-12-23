#include "tact/tf/tf_graph.hpp"

struct A {};
struct B {};
struct C {};

using BadGraph = tact::tf::TfGraph<
  tact::tf::DynamicEdge<A, B>,
  tact::tf::DynamicEdge<B, C>,
  tact::tf::StaticEdge<C, A>>;

int main()
{
  (void)BadGraph::num_edges;
  return 0;
}
