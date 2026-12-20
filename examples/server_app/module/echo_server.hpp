#ifndef TACT_EXAMPLES_SERVER_APP_ECHO_SERVER_HPP
#define TACT_EXAMPLES_SERVER_APP_ECHO_SERVER_HPP

#include "tact/tact.hpp"
#include "types.hpp"

namespace server_app
{

struct Application;

/// 现成 Server：听 Ask，把 n 加倍后从 Answer 交回。
///
/// 用户只写 `serve`。`run` 由框架 take / deliver。
struct EchoServer : tact::Server<
                      Application,
                      Query,
                      tact::Topic<"Ask">,
                      Reply,
                      tact::Topic<"Answer">>
{
  using Server::Server;

  /// @param req 已 take 的请求
  /// @return 写入 Answer 的回复
  Reply serve(const Query & req) override;
};

}  // namespace server_app

#endif  // TACT_EXAMPLES_SERVER_APP_ECHO_SERVER_HPP
