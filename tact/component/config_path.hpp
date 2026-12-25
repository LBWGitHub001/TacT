#ifndef TACT_COMPONENT_CONFIG_PATH_HPP
#define TACT_COMPONENT_CONFIG_PATH_HPP

#include <cstdio>
#include <string>

namespace tact
{

/// 解析入口的位置参数：第一个非选项参数是配置路径。
///
/// 不拼接工程根。相对路径按进程工作目录理解，需要绝对路径的调用方自己解析。
///
/// @param argc 参数个数
/// @param argv 参数数组，`argv[0]` 是程序名
/// @param default_path 未给出路径时的缺省值；空串表示路径必填
/// @return 配置路径。请求帮助或缺少必填路径时打印用法并返回空串
inline std::string config_path(int argc, char * argv[], const std::string & default_path)
{
  std::string path = default_path;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "-h" || arg == "--help" || arg == "-?") {
      std::fprintf(stderr, "usage: %s [config.yaml]\n", argv[0]);
      return {};
    }
    if (!arg.empty() && arg.front() != '-') {
      path = arg;
      break;
    }
  }
  if (path.empty()) {
    std::fprintf(stderr, "usage: %s [config.yaml]\n", argv[0]);
  }
  return path;
}

}  // namespace tact

#endif  // TACT_COMPONENT_CONFIG_PATH_HPP
