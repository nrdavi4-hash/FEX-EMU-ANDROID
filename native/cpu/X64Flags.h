#pragma once
#include <cstdint>
namespace X64Flags {
constexpr std::uint64_t CF=1ULL<<0, PF=1ULL<<2, AF=1ULL<<4,
                        ZF=1ULL<<6, SF=1ULL<<7, OF=1ULL<<11;
std::uint64_t logic(std::uint64_t oldFlags,std::uint64_t result,unsigned bits);
std::uint64_t add(std::uint64_t oldFlags,std::uint64_t lhs,std::uint64_t rhs,
                  std::uint64_t result,unsigned bits);
std::uint64_t sub(std::uint64_t oldFlags,std::uint64_t lhs,std::uint64_t rhs,
                  std::uint64_t result,unsigned bits);
}
