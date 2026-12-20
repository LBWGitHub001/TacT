# 装配一个应用

[文档首页](api/index.html) · [API 参考](api/index.html#api) · [组件与装配](api/components.html)

以相机、检测和录制为例，先确定每个计算步骤由谁调用，再决定哪些数据需要跨线程传递。下面的类图展示对象归属。完整声明见 [组件与装配](api/components.html)。

```mermaid
classDiagram
  class Application {
    enable_memory Global
    enable_bus Global
    enable_wire
    compose modules
  }
  class Module {
    enable_port
    enable_trigger
    enable_thread
    enable_memory Local
    enable_bus Global
    enable_bus Local
    run()
  }
  class Process {
    enable_bus Global
    enable_bus Local
    parent()
  }
  class Algorithm
  class IAlgorithm
  class Trigger
  class InPort
  class OutPort
  class GlobalBus
  class LocalBus
  class GlobalMemory
  class LocalMemory
  Application --> Module : compose
  Application --> GlobalMemory : Bank lazy
  Application ..> Module : ctor if GlobalBus
  Trigger <|-- Module
  InPort <|-- Module
  OutPort <|-- Module
  Module --> LocalMemory : Bank lazy
  Module --> Process : compose
  Process --> Module : parent
  Process <|-- Algorithm
  IAlgorithm <|-- Algorithm
  Process --> IAlgorithm : call
  Module --> GlobalBus : ref
  Module --> LocalBus : ref
  GlobalBus <|-- GlobalMemory
  LocalBus <|-- LocalMemory
  Process --> LocalBus : ref
```

## 1. 声明组件

在 Application 中依次放入相机、检测和录制模块。模块构造时接收父应用，登记各自的端口。相机向检测和录制分别输出一条线，两路可以独立消费。

## 2. 绑定状态

在初始化阶段绑定共享的云台姿态和检测模块内部的状态机。共享初值应先于消费者准备好。检测模块把姿态传给解算过程，算法本身只接收业务数据。

## 3. 验证一帧

先同步运行一次，确认检测和录制看到同一帧。再切换为连续运行，观察较慢的录制分支是否影响检测。停机时按 [线程管理](Thread.md) 回收设备和框架线程。

## 继续阅读

- [最小应用源码](../examples/min_app/application.hpp)
- [端口与可靠交付](api/ports.html)
- [数据流机制](Dataflow.md)
