#include "CpuDispatcher.h"
#include <array>
#include <fstream>
namespace CpuDispatcher {
ElfType inspect(const std::string& p){std::ifstream f(p,std::ios::binary);std::array<unsigned char,20> h{};if(!f.read(reinterpret_cast<char*>(h.data()),h.size()))return ElfType::Unknown;if(h[0]!=0x7f||h[1]!='E'||h[2]!='L'||h[3]!='F')return ElfType::Unknown;unsigned m=h[18]|(unsigned(h[19])<<8);if(m==62)return ElfType::X86_64;if(m==183)return ElfType::AArch64;return ElfType::Other;}
const char* toString(ElfType t){switch(t){case ElfType::X86_64:return "x86_64";case ElfType::AArch64:return "AArch64";case ElfType::Other:return "outra";default:return "desconhecido";}}
}
