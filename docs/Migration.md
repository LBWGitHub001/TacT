# 从旧版 API 迁到 2.0

仓库证据中的上一发布声明是 CMake `0.1.0`。下文把交接时的接口称为**旧版 API**。

## 对照

| 用途 | 旧版 API | 2.0 |
|---|---|---|
| 输入端口 | `InPort<T, Topic<"RawFrame">>` | `InPort<T, "RawFrame">` |
| 输出端口 | `OutPort<T, Topic<"Target">>` | `OutPort<T, "Target">` |
| 可靠端口 | `RequestPort` / `ResponsePort` + `Topic<"X">` | 第二参数改为 `"X"` |
| 输入触发 | `InputTrigger<Topic<"RawFrame">>` | `Listen<"RawFrame">` |
| 信号 | `SignalTrigger` | `Signal`（`SignalTrigger` 仍可用） |
| 收发 | `this->Port::get<Topic<"X">>()` | `get<"X">()` |
| 总线 | `CREATE_GLOBAL_BUS(yaw)` | `InitBus(yaw)` |
| 句柄 | `GlobalBus<T, Topic<"N">>::ReadOnly` | `GlobalRead<T, "N">` |
| 参数 | `std::get<int>(table.value().get("gain"))` | `initParam(params); params.get<int>("gain")` |

## 语义

- Topic 仍是编译期身份。字符串大小写敏感，改名即改类型。
- `Listen<"X">` 只等待同名 InPort，其它输入不唤醒。
- `InitBus` 按句柄 `scope_type` 选择全局或局部槽，不能用裸指针绕过权限。指针重载仅用于旧夹具迁移。
- `params.get_or` 只在键缺失时用默认值，类型错误和未绑定仍抛异常。
- 模板组件里仍须写 `this->template get<"X">()`，这是 C++ 两阶段查找，不是框架约定。

## 完整组件对照

旧版：

```cpp
struct Detector : tact::Module<Host, tact::InputTrigger<tact::Topic<"RawFrame">>,
                               tact::InPort<int, tact::Topic<"RawFrame">>,
                               tact::OutPort<bool, tact::Topic<"Target">>> {
  void run() override {
    if (const auto * frame = this->Port::get<tact::Topic<"RawFrame">>())
      this->Port::send<tact::Topic<"Target">>(*frame > 0);
  }
};
```

2.0：

```cpp
struct Detector : tact::Module<Host, tact::Listen<"RawFrame">,
                               tact::InPort<int, "RawFrame">,
                               tact::OutPort<bool, "Target">> {
  void run() override {
    if (const auto * frame = get<"RawFrame">())
      send<"Target">(*frame > 0);
  }
};
```
