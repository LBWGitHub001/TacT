# 教程术语表

正文用简体中文。英文 API、编译器输出和命令保留原貌。

| 术语 | 含义 |
|---|---|
| 应用 | `tact::Application<...>`，自动构造直接组件。常规父类型是 `tact::Application<>` |
| 组件 | Application、Module、Process、Device、Router、Initial |
| 直接组件 | 写在 Application 类型列表中的类型，可用 `getComponent<T>()` 取得 |
| 依赖 | `tact::Depends<T...>`，只约束构造和初始化顺序 |
| 端口 | `InPort` / `OutPort`，同名 Topic 自动接线；普通端口允许覆盖 |
| 可靠交付 | `deliver` 等待对端 `take`；`take` 只表示接收确认 |
| 触发器 | `Timer`、`Listen<"Topic">`、`Signal`；决定 Module 何时执行 `run` |
| 唤醒 | 触发器让等待中的模块离开 `wait` 并调用 `run` |
| 发布版本 | OutPort 每次 `send` 增加的 generation |
| 不同版本消费 | InPort 读到新 generation 的次数，不是 `run` 次数 |
| 覆盖 / 跳过 | 消费者未读到的中间版本；W2004 统计跳过比例 |
| 去重 | 业务按帧号丢弃重复输入，与端口覆盖不是同一件事 |
| 总线 | `GlobalBus` 带时间键；`LocalBus` 只保留当前值 |
| 空槽 | 句柄已绑定但还没有写入；`latest()` 为空 |
| 未绑定 | 未调用 `InitBus`；访问时为 E4009，不是 E4007 |
| 快照 | 某一章结束时可独立构建的程序，不必复制上一课源文件 |
| System | 旧名，仅出现在迁移说明 |
