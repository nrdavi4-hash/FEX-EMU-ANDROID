#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

namespace OrbisHle {
using Handler = std::function<std::int64_t(const std::uint64_t*, std::size_t)>;

class Registry {
public:
    bool registerFunction(std::uint32_t module, std::uint32_t library,
                          std::uint32_t nid, Handler handler);
    std::int64_t dispatch(std::uint32_t module, std::uint32_t library,
                          std::uint32_t nid, const std::uint64_t* args,
                          std::size_t count) const;
    std::size_t size() const;
    static constexpr std::int64_t NotImplemented = -38; // ENOSYS-style sentinel
private:
    static std::uint64_t key(std::uint32_t module, std::uint32_t library, std::uint32_t nid);
    std::unordered_map<std::uint64_t, Handler> handlers_;
};

std::string diagnostics();

} // namespace OrbisHle
