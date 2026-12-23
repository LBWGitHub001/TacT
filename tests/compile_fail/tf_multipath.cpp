#include "tact/tf/tf_graph.hpp"

struct Odom {};
struct Gimbal {};
struct Camera {};
struct Muzzle {};

// 菱形多径：Odom -> Gimbal -> Camera 与 Odom -> Muzzle -> Camera
using BadGraph = tact::tf::TfGraph<
  tact::tf::DynamicEdge<Odom, Gimbal>,
  tact::tf::StaticEdge<Gimbal, Camera>,
  tact::tf::StaticEdge<Odom, Muzzle>,
  tact::tf::StaticEdge<Muzzle, Camera>>;

int main()
{
  (void)BadGraph::num_edges;
  return 0;
}
