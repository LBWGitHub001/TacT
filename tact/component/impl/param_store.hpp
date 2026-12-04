#ifndef TACT_COMPONENT_IMPL_PARAM_STORE_HPP
#define TACT_COMPONENT_IMPL_PARAM_STORE_HPP

#ifndef TACT_WITH_YAML
#error "ParamStore 需要 yaml-cpp：链接 tact::yaml（CMake 选项 TACT_WITH_YAML=ON）"
#endif

#include <yaml-cpp/yaml.h>

#include <cstddef>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <utility>

#if defined(__has_include)
#if __has_include(<cxxabi.h>)
#include <cxxabi.h>
#define TACT_PARAM_HAS_CXA_DEMANGLE 1
#endif
#endif

namespace tact
{

class ParamSection;

namespace param_detail
{

/// @param ti 类型信息
/// @return 可读类型名（能 demangle 则 demangle）
inline std::string type_name(const std::type_info & ti)
{
#ifdef TACT_PARAM_HAS_CXA_DEMANGLE
  int status = 0;
  char * demangled = abi::__cxa_demangle(ti.name(), nullptr, nullptr, &status);
  std::string out = (status == 0 && demangled != nullptr) ? demangled : ti.name();
  std::free(demangled);
  return out;
#else
  return ti.name();
#endif
}

/// 沿点号路径找节点，不改动 YAML 树。
///
/// @param root 根节点
/// @param key 点号路径，如 `ekf.outpost.radius`
/// @return 找到的节点；任一层缺失或不是映射则为空
inline std::optional<YAML::Node> find_node(const YAML::Node & root, const std::string & key)
{
  YAML::Node cur = root;
  std::size_t begin = 0;
  while (true) {
    const std::size_t dot = key.find('.', begin);
    const std::string part = key.substr(begin, dot == std::string::npos ? dot : dot - begin);
    if (part.empty() || !cur.IsMap()) {
      return std::nullopt;
    }
    const YAML::Node & const_cur = cur;  // const 版 operator[] 不会插入缺失的 key
    YAML::Node next = const_cur[part];
    if (!next.IsDefined()) {
      return std::nullopt;
    }
    cur.reset(next);  // 不能写 cur = next：yaml-cpp 的赋值会改写 cur 指向的节点，即污染根
    if (dot == std::string::npos) {
      return cur;
    }
    begin = dot + 1;
  }
}

}  // namespace param_detail

/// 只读键值参数表。只给 `ParaServer` 在 `init()` 里把 YAML 转成结构体，不给业务 Module 直接查。
///
/// 业务侧拿的是 `GlobalBus<P, Topic>::ReadOnly`，热路径读的是 Bus 里那份 `P`。
///
/// - 解析后的 YAML 树不会被修改；类型转换后的值缓存在表里，按 “完整 key + 类型” 区分。
///   同一 key、同一类型多次申请返回同一个地址；同一 key 用不同类型各自独立缓存。
/// - 所有访问函数只返回 `const T &`，没有可写入口。
/// - 缓存只在首次申请时写入，由互斥量保护；返回的引用在表销毁前一直有效。
/// - 错误一律抛 `std::runtime_error`，信息含完整 key、配置来源和期望类型。
class ParamStore
{
 public:
  ParamStore() = default;
  ParamStore(const ParamStore &) = delete;
  ParamStore & operator=(const ParamStore &) = delete;

  /// 从文件载入。只能载入一次，载入后不可更换内容。
  ///
  /// @param path 文件路径，按原样打开
  /// @throws std::runtime_error 文件不存在、YAML 语法错误、或已载入过
  void load_file(const std::string & path)
  {
    std::lock_guard<std::mutex> lock(mu_);
    require_not_loaded();
    try {
      root_ = YAML::LoadFile(path);
    } catch (const YAML::BadFile &) {
      throw std::runtime_error("无法打开配置文件: " + path);
    } catch (const YAML::Exception & e) {
      throw std::runtime_error("配置文件解析失败: " + path + " (" + e.what() + ")");
    }
    source_ = path;
    loaded_ = true;
  }

  /// 从文本载入，供测试或内嵌配置用。只能载入一次。
  ///
  /// @param text YAML 文本
  /// @param label 错误信息里显示的来源名
  /// @throws std::runtime_error YAML 语法错误，或已载入过
  void load_text(const std::string & text, const std::string & label = "<text>")
  {
    std::lock_guard<std::mutex> lock(mu_);
    require_not_loaded();
    try {
      root_ = YAML::Load(text);
    } catch (const YAML::Exception & e) {
      throw std::runtime_error("配置解析失败: " + label + " (" + e.what() + ")");
    }
    source_ = label;
    loaded_ = true;
  }

  /// @return 是否已载入配置
  bool loaded() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return loaded_;
  }

  /// @return 配置来源：文件路径或文本标签
  std::string source() const
  {
    std::lock_guard<std::mutex> lock(mu_);
    return source_;
  }

  /// 取必填参数。
  ///
  /// @tparam T 目标类型，交给 yaml-cpp 的 `as<T>()` 转换
  /// @param key 点号路径，如 `ekf.outpost.radius`
  /// @return 缓存里的只读引用，地址稳定
  /// @throws std::runtime_error key 缺失、类型不匹配、或尚未载入
  template <typename T>
  const T & get(const std::string & key) const
  {
    std::lock_guard<std::mutex> lock(mu_);
    require_loaded(key);
    const CacheKey ck{key, std::type_index(typeid(T))};
    auto it = cache_.find(ck);
    if (it != cache_.end()) {
      if (it->second.is_default) {
        throw missing(key);  // 该 key 只有默认值，没有真实配置
      }
      return *static_cast<const T *>(it->second.ptr.get());
    }
    const std::optional<YAML::Node> node = param_detail::find_node(root_, key);
    if (!node) {
      throw missing(key);
    }
    return store<T>(ck, convert<T>(*node, key), false);
  }

  /// 取可选参数。key 缺失时返回（并缓存）默认值；key 存在但类型不匹配仍抛异常。
  ///
  /// 默认值由该 key 与类型上第一次申请决定，之后同 key 同类型返回同一份。
  ///
  /// @tparam T 目标类型
  /// @param key 点号路径
  /// @param fallback key 缺失时使用的值
  /// @return 缓存里的只读引用，地址稳定
  /// @throws std::runtime_error 类型不匹配，或尚未载入
  template <typename T>
  const T & get_or(const std::string & key, T fallback) const
  {
    std::lock_guard<std::mutex> lock(mu_);
    require_loaded(key);
    const CacheKey ck{key, std::type_index(typeid(T))};
    auto it = cache_.find(ck);
    if (it != cache_.end()) {
      return *static_cast<const T *>(it->second.ptr.get());
    }
    const std::optional<YAML::Node> node = param_detail::find_node(root_, key);
    if (!node) {
      return store<T>(ck, std::move(fallback), true);
    }
    return store<T>(ck, convert<T>(*node, key), false);
  }

  /// 把 key 对应的子树转成 `T` 并返回一份值。空 key 表示根节点。不进缓存。
  ///
  /// @tparam T 目标类型，交给 yaml-cpp 的 `as<T>()`
  /// @param key 点号路径；空串表示整份文档
  /// @return 转换后的值
  /// @throws std::runtime_error key 缺失、类型不匹配、或尚未载入
  template <typename T>
  T take(const std::string & key) const
  {
    std::lock_guard<std::mutex> lock(mu_);
    const std::string shown = key.empty() ? std::string("<root>") : key;
    require_loaded(shown);
    if (key.empty()) {
      return convert<T>(root_, shown);
    }
    const std::optional<YAML::Node> node = param_detail::find_node(root_, key);
    if (!node) {
      throw missing(key);
    }
    return convert<T>(*node, key);
  }

  /// 带前缀的只读视图，省去重复写前缀。
  ///
  /// @param prefix 点号路径前缀，如 `ekf`
  /// @return 视图；不能比本表活得久
  ParamSection section(std::string prefix) const;

 private:
  struct Entry
  {
    std::unique_ptr<void, void (*)(void *)> ptr;
    bool is_default;
  };
  using CacheKey = std::pair<std::string, std::type_index>;

  void require_not_loaded() const
  {
    if (loaded_) {
      throw std::runtime_error("配置已载入过，不可重复载入: " + source_);
    }
  }

  void require_loaded(const std::string & key) const
  {
    if (!loaded_) {
      throw std::runtime_error("读取参数 '" + key + "' 前必须先载入配置");
    }
  }

  std::runtime_error missing(const std::string & key) const
  {
    return std::runtime_error("参数 '" + key + "' 缺失 (来源: " + source_ + ")");
  }

  template <typename T>
  T convert(const YAML::Node & node, const std::string & key) const
  {
    try {
      return node.as<T>();
    } catch (const YAML::Exception & e) {
      throw std::runtime_error(
        "参数 '" + key + "' 类型不匹配: 期望 " + param_detail::type_name(typeid(T)) +
        " (来源: " + source_ + ", " + e.what() + ")");
    }
  }

  template <typename T>
  const T & store(const CacheKey & ck, T value, bool is_default) const
  {
    std::unique_ptr<T> owned = std::make_unique<T>(std::move(value));
    T * raw = owned.get();
    Entry entry{
      std::unique_ptr<void, void (*)(void *)>(
        owned.release(), [](void * p) { delete static_cast<T *>(p); }),
      is_default};
    cache_.emplace(ck, std::move(entry));
    return *raw;
  }

  mutable std::mutex mu_;
  YAML::Node root_;
  std::string source_;
  bool loaded_ = false;
  mutable std::map<CacheKey, Entry> cache_;
};

/// `ParamStore` 的带前缀只读视图。
class ParamSection
{
 public:
  /// @param store 被视图的表
  /// @param prefix 点号路径前缀；空表示根
  ParamSection(const ParamStore & store, std::string prefix)
      : store_(&store), prefix_(std::move(prefix))
  {}

  /// @see ParamStore::get
  template <typename T>
  const T & get(const std::string & key) const
  {
    return store_->get<T>(full(key));
  }

  /// @see ParamStore::get_or
  template <typename T>
  const T & get_or(const std::string & key, T fallback) const
  {
    return store_->get_or<T>(full(key), std::move(fallback));
  }

  /// 再下一层前缀。
  ParamSection section(const std::string & sub) const { return ParamSection(*store_, full(sub)); }

 private:
  std::string full(const std::string & key) const
  {
    return prefix_.empty() ? key : prefix_ + "." + key;
  }

  const ParamStore * store_;
  std::string prefix_;
};

inline ParamSection ParamStore::section(std::string prefix) const
{
  return ParamSection(*this, std::move(prefix));
}

}  // namespace tact

#undef TACT_PARAM_HAS_CXA_DEMANGLE

#endif  // TACT_COMPONENT_IMPL_PARAM_STORE_HPP
