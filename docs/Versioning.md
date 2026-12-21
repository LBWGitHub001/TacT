# 版本规则

CMake 工程版本与 `tact/version.hpp` 必须一致。当前为 **2.0.0**。直接包含源码头文件即可查询，不必先运行 CMake。

```cpp
#include "tact/tact.hpp"

static_assert(tact::version::at_least(2, 0, 0));
const char * v = tact::version::string;  // "2.0.0"
```

| 字段 | 含义 |
|---|---|
| `major` | 不兼容的公共 API 变更 |
| `minor` | 向后兼容的功能增加 |
| `patch` | 向后兼容的缺陷修复 |

`at_least(major, minor, patch)` 按三元组比较。尚未正式发布的 2.0.0 记在 Changelog 的 Unreleased 条目。
