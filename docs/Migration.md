# 从旧版 API 迁到 2.0

## 从 2.0 迁到 2.1（GSM 移除自动插值与引入 `tact::tf`）

### 破坏性变更

- **基础 `GlobalMemory` 移除自动插值**：`GlobalMemory::lookup(Timestamp t)` 不再是虚函数（同时移除 `virtual ~GlobalMemory()`），基础 `GlobalBus::at(Timestamp t)` 仅执行精确时间戳匹配。
- **迁移路径**：
  - 若业务代码此前通过继承 `GlobalMemory` 并覆盖 `lookup()` 实现坐标系或姿态插值，请改用可选模块 `tact::tf`（开启 `-DTACT_WITH_TF=ON` 并链接 `tact::tf`，详见 [docs/TF.md](TF.md)）。
  - `tact::tf` 直接复用 `GlobalMemoryBank::ensure_custom`，提供零堆分配定长环形缓冲区、编译期无多径拓扑校验、调用端懒求解自动求逆以及 `NotInitialized` / `TooOld` / `TooNew` 显式错误状态。

---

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
| 初值 | `init_memory<int, Topic<"GimbalYaw">>(8)` | `init_memory<int, "GimbalYaw">(8)` |
| 参数 | `std::get<int>(table.value().get("gain"))` | `initParam(params); params.get<int>("gain")` |

## Application 统一检查

此前开发版的 `tact::System<T...>` 已合并到 `tact::Application<T...>`。单独包含头文件时改用 `tact/component/application.hpp`。旧手动装配类 `ManualSystem` 改为 `ManualApplication`。若派生类也叫 Application，请通过 AppBase 别名调用基类构造函数，见第 12 课。

保留组件定义中的 `using Host = tact::Application<>;`。用 `using Application = tact::Application<Camera, Fusion, Imu>;` 代替原来的装配类，删除重复的直接组件成员和手写断言。将 `app.fusion` 改成 `app.getComponent<Fusion>()`。

需要保留旧的手写成员、特殊构造顺序或多个同类型实例时，使用 `ManualApplication<组件列表...>`，继续手动传入依赖。自动模式下重复声明成员会造成重复接线或多余实例。

模块直接调用另一组件时，在 Module 模板参数中加入 `tact::Depends<Camera>`，保留 `using Module::Module;`，在 init 或 run 内调用 `getComponent<Camera>().on_frame(time)`。组件构造期间依赖尚未绑定。跨线程访问仍需自行同步，数据流优先使用端口。

额外构造参数按类型指定。例如 `App app(tact::componentArgs<Driver>(42));` 自动调用 Driver(host, 42)。派生应用可在构造函数中向 Application 转发这些参数。见第 12、22 和 35 课。

Application 从首个组件推导共同宿主，自动构造所有直接组件并传入宿主引用。每种类型只能列一次。框架在编译期解析 Depends 和端口。先满足显式依赖，再优先构造上游，条件相同时按声明顺序选择。初始化沿用构造顺序，销毁顺序相反。嵌套的 Process 由所属 Module 持有。用 getComponent 按类型访问同一应用中的实例。

空的 `Application<>` 仍可作为组件宿主，原有能力混入形式继续可用。只有实例化完整的 Application 类型才会触发检查，单独写一个未使用的类型别名不会强制实例化。

## 启动检查

原先由两个 Listen 互相等待的应用会在 `init()` 抛出 E6001。让一个组件由 Timer 驱动，或在初始化时实际发布首帧。只有确实由外部回调启动的模块才声明 `external_event_source = true`，这部分依赖仍需实机确认。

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
