#ifndef TACT_MEMORY_MEMORY_HPP
#define TACT_MEMORY_MEMORY_HPP

#include "tact/core/data/topic.hpp"
#include "tact/memory/global_memory.hpp"
#include "tact/memory/local_memory.hpp"

namespace tact
{

template <typename Type, FixedString Name>
using GlobalRead = typename GlobalBus<Type, Topic<Name>>::ReadOnly;

template <typename Type, FixedString Name>
using GlobalWrite = typename GlobalBus<Type, Topic<Name>>::WriteOnly;

template <typename Type, FixedString Name>
using GlobalRW = typename GlobalBus<Type, Topic<Name>>::ReadWrite;

template <typename Type, FixedString Name>
using LocalRead = typename LocalBus<Type, Topic<Name>>::ReadOnly;

template <typename Type, FixedString Name>
using LocalWrite = typename LocalBus<Type, Topic<Name>>::WriteOnly;

template <typename Type, FixedString Name>
using LocalRW = typename LocalBus<Type, Topic<Name>>::ReadWrite;

}  // namespace tact

#endif  // TACT_MEMORY_MEMORY_HPP

