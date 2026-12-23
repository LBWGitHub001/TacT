#include "tact/tf/tf_graph.hpp"

struct A {};

using BadGraph = tact::tf::TfGraph<tact::tf::StaticEdge<A, A>>;

int main()
{
  (void)BadGraph::num_edges;
  return 0;
}
