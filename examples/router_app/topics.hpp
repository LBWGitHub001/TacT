#ifndef TACT_EXAMPLES_ROUTER_APP_TOPICS_HPP
#define TACT_EXAMPLES_ROUTER_APP_TOPICS_HPP

namespace router_app
{

struct FanCtrl
{};
struct SelCtrl
{};
struct Cam
{};
struct ToA
{};
struct ToB
{};
struct InA
{};
struct InB
{};
struct Picked
{};

struct Frame
{
  int id = 0;
};

}  // namespace router_app

#endif  // TACT_EXAMPLES_ROUTER_APP_TOPICS_HPP
