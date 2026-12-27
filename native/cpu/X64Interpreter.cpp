#include "X64Interpreter.h"
#include "X64Flags.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

namespace X64Interpreter {
namespace {
struct State { std::array<std::uint64_t,16> r{}; std::uint64_t rip=0,flags=2,count=0; };
template<class T> bool fetch(OrbisGuestMemory::AddressSpace& m,State& s,T& v){
 if(!m.read(s.rip,&v,sizeof(T),OrbisGuestMemory::Execute)) return false;
 if(s.rip>std::numeric_limits<std::uint64_t>::max()-sizeof(T)) return false;
 s.rip+=sizeof(T); return true;
}
bool push(State& s,OrbisGuestMemory::AddressSpace& m,std::uint64_t stackBase,std::uint64_t value){
 if(s.r[4]<stackBase+8) return false; s.r[4]-=8; return m.write(s.r[4],&value,8);
}
bool pop(State& s,OrbisGuestMemory::AddressSpace& m,std::uint64_t stackEnd,std::uint64_t& value){
 if(s.r[4]>stackEnd-8 || !m.read(s.r[4],&value,8)) return false; s.r[4]+=8; return true;
}
}
Result run(OrbisGuestMemory::AddressSpace& memory,std::uint64_t stackBase,
           std::size_t stackSize,std::uint64_t entry,std::uint64_t budget){
 Result out; State s; s.rip=entry;
 if(stackSize<32 || stackBase>std::numeric_limits<std::uint64_t>::max()-stackSize){
  out.detail="Stack convidada inválida."; return out;
 }
 const auto stackEnd=stackBase+stackSize;
 s.r[4]=stackEnd-16;
 while(s.count<budget){
  const auto instruction=s.rip; std::uint8_t b=0;
  if(!fetch(memory,s,b)){out.reason=Result::Reason::MemoryFault;out.detail="Falha ao buscar instrução (região sem permissão EXEC).";break;}
  std::uint8_t rex=0;
  if(b>=0x40&&b<=0x4f){rex=b;if(!fetch(memory,s,b)){out.reason=Result::Reason::MemoryFault;out.detail="Prefixo REX truncado.";break;}}
  const bool w=(rex&8)!=0; const unsigned rexR=(rex>>2)&1,rexB=rex&1;
  ++s.count;
  if(b==0x90) continue;
  if(b==0xf4){out.reason=Result::Reason::Halted;out.detail="HLT convidado.";break;}
  if(b==0x0f){
   std::uint8_t second=0;if(!fetch(memory,s,second)){out.reason=Result::Reason::MemoryFault;out.detail="Opcode 0F truncado.";break;}
   if(second==0x05){out.reason=Result::Reason::UnsupportedInstruction;out.detail="SYSCALL interceptado: dispatcher Orbis ainda não implementado.";break;}
   if(second==0x84||second==0x85){
    std::int32_t rel=0;if(!fetch(memory,s,rel)){out.reason=Result::Reason::MemoryFault;out.detail="Jcc truncado.";break;}
    const bool take=second==0x84?((s.flags&X64Flags::ZF)!=0):((s.flags&X64Flags::ZF)==0);
    if(take)s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+rel);continue;
   }
   out.reason=Result::Reason::UnsupportedInstruction;out.detail="Opcode 0F não suportado.";break;
  }
  if(b>=0xb8&&b<=0xbf){
   const unsigned reg=(b-0xb8)+(rexB?8:0);
   if(w){std::uint64_t imm=0;if(!fetch(memory,s,imm)){out.reason=Result::Reason::MemoryFault;out.detail="MOV imm64 truncado.";break;}s.r[reg]=imm;}
   else{std::uint32_t imm=0;if(!fetch(memory,s,imm)){out.reason=Result::Reason::MemoryFault;out.detail="MOV imm32 truncado.";break;}s.r[reg]=imm;}
   continue;
  }
  if(b>=0x50&&b<=0x57){const unsigned reg=(b-0x50)+(rexB?8:0);if(!push(s,memory,stackBase,s.r[reg])){out.reason=Result::Reason::MemoryFault;out.detail="PUSH fora da stack.";break;}continue;}
  if(b>=0x58&&b<=0x5f){const unsigned reg=(b-0x58)+(rexB?8:0);if(!pop(s,memory,stackEnd,s.r[reg])){out.reason=Result::Reason::MemoryFault;out.detail="POP fora da stack.";break;}continue;}
  if(b==0xc3){std::uint64_t target=0;if(!pop(s,memory,stackEnd,target)){out.reason=Result::Reason::Returned;out.detail="RET sem endereço de retorno.";break;}s.rip=target;if(!target){out.reason=Result::Reason::Returned;out.detail="RET para endereço nulo.";break;}continue;}
  if(b==0xeb||b==0xe9){
   std::int32_t rel=0;if(b==0xeb){std::uint8_t x=0;if(!fetch(memory,s,x)){out.reason=Result::Reason::MemoryFault;out.detail="JMP curto truncado.";break;}rel=static_cast<std::int8_t>(x);}else if(!fetch(memory,s,rel)){out.reason=Result::Reason::MemoryFault;out.detail="JMP truncado.";break;}
   s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+rel);continue;
  }
  if(b==0x74||b==0x75){
   std::uint8_t x=0;if(!fetch(memory,s,x)){out.reason=Result::Reason::MemoryFault;out.detail="Jcc curto truncado.";break;}
   const bool take=b==0x74?((s.flags&X64Flags::ZF)!=0):((s.flags&X64Flags::ZF)==0);
   if(take)s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+static_cast<std::int8_t>(x));continue;
  }
  if(b==0xe8){
   std::int32_t rel=0;if(!fetch(memory,s,rel)||!push(s,memory,stackBase,s.rip)){out.reason=Result::Reason::MemoryFault;out.detail="CALL inválido.";break;}
   s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+rel);continue;
  }
  if(b==0x89||b==0x8b||b==0x31||b==0x33||b==0x01||b==0x03||b==0x29||b==0x2b||b==0x39||b==0x3b){
   std::uint8_t m=0;if(!fetch(memory,s,m)){out.reason=Result::Reason::MemoryFault;out.detail="ModRM truncado.";break;}
   if((m>>6)!=3){out.reason=Result::Reason::UnsupportedInstruction;out.detail="Endereçamento de memória ainda não suportado.";break;}
   const unsigned reg=((m>>3)&7)+(rexR?8:0),rm=(m&7)+(rexB?8:0);
   const bool reverse=(b==0x8b||b==0x33||b==0x03||b==0x2b||b==0x3b);
   const unsigned dst=reverse?reg:rm,src=reverse?rm:reg;
   const unsigned bits=w?64:32;const std::uint64_t mask=w?~0ULL:0xffffffffULL;
   const auto a=s.r[dst]&mask,c=s.r[src]&mask;
   if(b==0x89||b==0x8b)s.r[dst]=w?c:static_cast<std::uint32_t>(c);
   else if(b==0x31||b==0x33){const auto v=(a^c)&mask;s.r[dst]=v;s.flags=X64Flags::logic(s.flags,v,bits);}
   else if(b==0x01||b==0x03){const auto v=(a+c)&mask;s.r[dst]=v;s.flags=X64Flags::add(s.flags,a,c,v,bits);}
   else if(b==0x29||b==0x2b){const auto v=(a-c)&mask;s.r[dst]=v;s.flags=X64Flags::sub(s.flags,a,c,v,bits);}
   else s.flags=X64Flags::sub(s.flags,a,c,(a-c)&mask,bits);
   continue;
  }
  out.reason=Result::Reason::UnsupportedInstruction;
  out.detail="Instrução x86-64 não implementada pelo interpretador experimental.";
  (void)instruction;break;
 }
 if(s.count>=budget){out.reason=Result::Reason::InstructionBudget;out.detail="Limite de instruções atingido.";}
 out.instructions=s.count;out.rip=s.rip;return out;
}
const char* reasonName(Result::Reason r){
 switch(r){case Result::Reason::Halted:return "HALTED";case Result::Reason::Returned:return "RETURNED";case Result::Reason::UnsupportedInstruction:return "UNSUPPORTED";case Result::Reason::MemoryFault:return "MEMORY_FAULT";case Result::Reason::InstructionBudget:return "BUDGET";}return "UNKNOWN";
}
}
