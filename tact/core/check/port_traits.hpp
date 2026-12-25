#ifndef TACT_CORE_CHECK_PORT_TRAITS_HPP
#define TACT_CORE_CHECK_PORT_TRAITS_HPP

#include <type_traits>

namespace tact
{
namespace check_detail
{

template <typename T>
struct IsInPort : std::false_type
{};

template <typename T>
struct IsOutPort : std::false_type
{};

template <typename T>
struct IsStrictOutPort : std::false_type
{};

template <typename T>
struct IsStreamPort : std::false_type
{};

template <typename T>
struct IsReliablePort : std::false_type
{};

template <typename T, typename = void>
struct PortTopic
{};

template <typename T>
struct PortTopic<T, std::void_t<typename T::TopicTag>>
{
  using type = typename T::TopicTag;
};

template <typename T, typename = void>
struct PortPayload
{};

template <typename T>
struct PortPayload<T, std::void_t<typename T::Payload>>
{
  using type = typename T::Payload;
};

template <typename T>
constexpr bool is_in_port_v = IsInPort<T>::value;

template <typename T>
constexpr bool is_out_port_v = IsOutPort<T>::value;

template <typename T>
constexpr bool is_strict_out_port_v = IsStrictOutPort<T>::value;

template <typename T>
constexpr bool is_stream_port_v = IsStreamPort<T>::value;

template <typename T>
constexpr bool is_reliable_port_v = IsReliablePort<T>::value;

template <typename T>
constexpr bool is_port_v = is_in_port_v<T> || is_out_port_v<T>;

}  // namespace check_detail
}  // namespace tact

#endif  // TACT_CORE_CHECK_PORT_TRAITS_HPP
