#ifndef TACT_EXAMPLES_SERVER_APP_TYPES_HPP
#define TACT_EXAMPLES_SERVER_APP_TYPES_HPP

namespace server_app
{

/// 调用端发出的请求。n 是序号。
struct Query
{
  int n = 0;
};

/// Server 的回复。value 是处理后的结果。
struct Reply
{
  int n = 0;
  int value = 0;
};

/// 示例里连续发出的请求次数。
inline constexpr int kQueryCount = 5;

}  // namespace server_app

#endif  // TACT_EXAMPLES_SERVER_APP_TYPES_HPP
