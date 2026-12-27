#include "OrbisHle.h"
#include <utility>

namespace OrbisHle {
std::uint64_t Registry::key(std::uint32_t module, std::uint32_t library, std::uint32_t nid) {
    // A deterministic 64-bit key; collisions are checked by callers' test vectors.
    return (static_cast<std::uint64_t>(module) << 32) ^
           (static_cast<std::uint64_t>(library) << 16) ^ nid;
}
bool Registry::registerFunction(std::uint32_t module, std::uint32_t library,
                                std::uint32_t nid, Handler handler) {
    if (!handler || module > 0xffffU || library > 0xffffU) return false;
    return handlers_.emplace(key(module, library, nid), std::move(handler)).second;
}
std::int64_t Registry::dispatch(std::uint32_t module, std::uint32_t library,
                                std::uint32_t nid, const std::uint64_t* args,
                                std::size_t count) const {
    if (module > 0xffffU || library > 0xffffU) return NotImplemented;
    const auto it = handlers_.find(key(module, library, nid));
    if (it == handlers_.end() || (!args && count != 0)) return NotImplemented;
    return it->second(args, count);
}
std::size_t Registry::size() const { return handlers_.size(); }
std::string diagnostics() {
    return "Orbis HLE: registro de NIDs disponível; bibliotecas oficiais e syscalls PS4 ainda não mapeadas.";
}
} // namespace OrbisHle
