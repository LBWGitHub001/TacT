#ifndef REFACTOR_FRAMEWORK_CHECK_PORT_TRAITS_HPP
#define REFACTOR_FRAMEWORK_CHECK_PORT_TRAITS_HPP

#include <type_traits>

#include "framework/port/in_port.hpp"
#include "framework/port/out_port.hpp"

namespace refactor
{
namespace check_detail
{

template <typename T>
struct IsInPort : std::false_type
{};

template <typename Type, typename Topic>
struct IsInPort<InPort<Type, Topic>> : std::true_type
{};

template <typename T>
struct IsOutPort : std::false_type
{};

template <typename Type, typename Topic>
struct IsOutPort<OutPort<Type, Topic>> : std::true_type
{};

template <typename T>
struct PortTopic;

template <typename Type, typename Topic>
struct PortTopic<InPort<Type, Topic>>
{
  using type = Topic;
};

template <typename Type, typename Topic>
struct PortTopic<OutPort<Type, Topic>>
{
  using type = Topic;
};

template <typename T>
struct PortPayload;

template <typename Type, typename Topic>
struct PortPayload<InPort<Type, Topic>>
{
  using type = Type;
};

template <typename Type, typename Topic>
struct PortPayload<OutPort<Type, Topic>>
{
  using type = Type;
};

template <typename T>
constexpr bool is_in_port_v = IsInPort<T>::value;

template <typename T>
constexpr bool is_out_port_v = IsOutPort<T>::value;

template <typename T>
constexpr bool is_port_v = is_in_port_v<T> || is_out_port_v<T>;

}  // namespace check_detail
}  // namespace refactor

#endif  // REFACTOR_FRAMEWORK_CHECK_PORT_TRAITS_HPP
