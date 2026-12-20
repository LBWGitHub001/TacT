#ifndef REFACTOR_EXAMPLES_MIN_APP_TYPES_HPP
#define REFACTOR_EXAMPLES_MIN_APP_TYPES_HPP

namespace min_app
{

struct ImageFrame
{
  int id = 0;
};

struct DetectionList
{
  int count = 0;
};

struct Transform
{
  double yaw = 0;
};

struct FsmState
{
  int n = 0;
};

}  // namespace min_app

#endif  // REFACTOR_EXAMPLES_MIN_APP_TYPES_HPP
