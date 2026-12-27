#include "MemoryManager.h"
#include <cstdint>
#include <limits>
namespace MemoryManager { bool validateRange(const void* p,std::size_t n){if(!p&&n)return false;auto a=reinterpret_cast<std::uintptr_t>(p);return n<=std::numeric_limits<std::uintptr_t>::max()-a;}}
