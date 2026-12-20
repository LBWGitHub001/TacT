#ifndef REFACTOR_EXAMPLES_PORT_LINE_TYPES_HPP
#define REFACTOR_EXAMPLES_PORT_LINE_TYPES_HPP

namespace port_line
{

/// 一拍一个样点。n 是序号，x 是当前值。
struct Sample
{
  int n = 0;
  float x = 0;
};

}  // namespace port_line

#endif  // REFACTOR_EXAMPLES_PORT_LINE_TYPES_HPP
