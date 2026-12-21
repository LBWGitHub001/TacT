#ifndef TACT_CORE_DATA_TOPIC_HPP
#define TACT_CORE_DATA_TOPIC_HPP

#include <cstddef>
#include <typeinfo>

namespace tact
{

/// C++20 结构类型字符串，用作 Topic 的编译期名字。
///
/// @tparam N 含结尾 `\0` 的长度
template <std::size_t N>
struct FixedString
{
  char value[N]{};

  /// @param text 字符串字面量
  constexpr FixedString(const char (&text)[N])
  {
    for (std::size_t i = 0; i < N; ++i) {
      value[i] = text[i];
    }
  }

  constexpr bool operator==(const FixedString &) const = default;
};

template <std::size_t N>
FixedString(const char (&)[N]) -> FixedString<N>;

/// 用字符串做成的 Topic。`Topic<"RawImage">` 与空标签类型一样，是编译期身份。
///
/// 同一条线两端写同一个字符串，得到同一个类型。不同字符串是不同 Topic。
///
/// @tparam Name Topic 名字
template <FixedString Name>
struct Topic
{
  static constexpr auto name = Name;
  static_assert(Name.value[0] != '\0', "[TACT-E1012] Topic 名称为空");
};

template <typename Tag>
const char * topic_label()
{
  if constexpr (requires { static_cast<const char *>(Tag::name.value); }) {
    return Tag::name.value;
  } else {
    return typeid(Tag).name();
  }
}

}  // namespace tact

#endif  // TACT_CORE_DATA_TOPIC_HPP
