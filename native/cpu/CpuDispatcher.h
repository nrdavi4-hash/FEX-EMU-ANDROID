#pragma once
#include <string>
namespace CpuDispatcher { enum class ElfType { Unknown, X86_64, AArch64, Other }; ElfType inspect(const std::string&); const char* toString(ElfType); }
