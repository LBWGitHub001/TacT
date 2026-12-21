#ifndef TACT_EXAMPLES_LEARN_12_REPLAY_EXERCISE_HPP
#define TACT_EXAMPLES_LEARN_12_REPLAY_EXERCISE_HPP

/// 学生练习草稿。默认构建不编译本文件。
/// 参考完整答案：application.hpp
///
/// 任务：
/// 1. 用 Device 发布带帧号的图像，并按同一时间键写入姿态。
/// 2. Detector 用 Listen 接收，同步调用解算与决策。
/// 3. 缺失姿态或不可见时输出 invalid，不得套用上一帧姿态。
/// 4. 处理端按帧号去重，重复的 44 不新增结果。
/// 5. 用独立条件停机，输入中断时也要退出。

#include "tact/tact.hpp"

namespace learn_12_exercise
{
using Host = tact::Application<>;

struct Frame
{
  int id;
  int pixel;
  bool visible;
};

struct Command
{
  int id;
  int correction;
  bool valid;
};

// 在此声明 Home / Camera / Detector / UartSink / Replay
// using Application = tact::Application<...>;

}  // namespace learn_12_exercise

#endif
