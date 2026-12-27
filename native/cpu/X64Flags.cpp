#include "X64Flags.h"
#include <bit>
namespace X64Flags {
namespace {
std::uint64_t mask(unsigned bits){return bits>=64?~0ULL:((1ULL<<bits)-1);}
std::uint64_t sign(unsigned bits){return 1ULL<<(bits-1);}
std::uint64_t common(std::uint64_t f,std::uint64_t result,unsigned bits){
 const auto v=result&mask(bits);
 if(v==0) f|=ZF;
 if(v&sign(bits)) f|=SF;
 if((std::popcount(static_cast<unsigned>(v&0xff))&1)==0) f|=PF;
 return f;
}
constexpr std::uint64_t arithmetic=CF|PF|AF|ZF|SF|OF;
}
std::uint64_t logic(std::uint64_t f,std::uint64_t result,unsigned bits){
 f&=~arithmetic; return common(f,result,bits);
}
std::uint64_t add(std::uint64_t f,std::uint64_t a,std::uint64_t b,std::uint64_t r,unsigned bits){
 const auto m=mask(bits),s=sign(bits); a&=m;b&=m;r&=m;f&=~arithmetic;
 if(r<a) f|=CF;
 if(((~(a^b)&(a^r))&s)!=0) f|=OF;
 if(((a^b^r)&0x10)!=0) f|=AF;
 return common(f,r,bits);
}
std::uint64_t sub(std::uint64_t f,std::uint64_t a,std::uint64_t b,std::uint64_t r,unsigned bits){
 const auto m=mask(bits),s=sign(bits); a&=m;b&=m;r&=m;f&=~arithmetic;
 if(a<b) f|=CF;
 if((((a^b)&(a^r))&s)!=0) f|=OF;
 if(((a^b^r)&0x10)!=0) f|=AF;
 return common(f,r,bits);
}
}
