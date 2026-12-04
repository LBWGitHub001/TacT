#ifndef REFACTOR_EXAMPLES_PARAM_APP_TOPICS_HPP
#define REFACTOR_EXAMPLES_PARAM_APP_TOPICS_HPP

namespace param_app
{

struct SrcToFilt {};
struct FiltToSink {};

struct Sample
{
  int n = 0;
  double x = 0;
};

}  // namespace param_app

#endif  // REFACTOR_EXAMPLES_PARAM_APP_TOPICS_HPP
