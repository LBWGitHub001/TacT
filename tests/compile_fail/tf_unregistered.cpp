#include "tact/tf/tf_graph.hpp"

struct A {};
struct B {};
struct Unknown {};

using Graph = tact::tf::TfGraph<tact::tf::StaticEdge<A, B>>;

int main()
{
  constexpr auto plan = Graph::find_path<A, Unknown>();
  (void)plan;
  return 0;
}
