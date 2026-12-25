#include <fstream>
#include <iostream>
#include <string>

#include "application.hpp"

#ifndef TACT_DUMP_NS
#error "TACT_DUMP_NS 必须由 CMake 定义为示例命名空间"
#endif

/// 构造示例 Application，把 `struct_for_view` 写到文件或 stdout。
///
/// CMake 用 `-DTACT_DUMP_NS=<namespace>` 指定示例。只装配、`init()`、不 `spin`，
/// 这样构建时出结构图不必跑完整示例。Bus 在 init 里创建，必须先 init 再 dump。
///
/// @param argc 参数个数
/// @param argv `argv[1]` 可选，输出 JSON 路径；缺省则打印到 stdout
/// @return 写入失败为 1，否则 0
int main(int argc, char * argv[])
{
  TACT_DUMP_NS::Application app;
#ifdef TACT_DUMP_TOPOLOGY_ONLY
  app.init_topology();
#else
  app.init();
#endif
  const std::string json = app.struct_for_view();
  if (argc >= 2) {
    std::ofstream out(argv[1]);
    if (!out) {
      std::cerr << "无法写入 " << argv[1] << '\n';
      return 1;
    }
    out << json;
    return out ? 0 : 1;
  }
  std::cout << json;
  return 0;
}
