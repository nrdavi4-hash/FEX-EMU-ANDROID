#include "X64Interpreter.h"
#include <array>
#include <cstring>
#include <limits>
#include <utility>

namespace X64Interpreter {
namespace {
constexpr std::uint64_t ZF = 1ULL << 6;
struct State {
    std::array<std::uint64_t,16> r{};
    std::uint64_t rip=0, flags=2, count=0;
};
bool range(std::uint64_t a,std::size_t n,std::uint64_t base,std::size_t size,std::size_t& off){
    if(a<base) return false;
    const auto d=a-base;
    if(d>size || n>size-static_cast<std::size_t>(d)) return false;
    off=static_cast<std::size_t>(d); return true;
}
bool readMem(const std::vector<std::uint8_t>& image,std::uint64_t ib,
             const std::vector<std::uint8_t>& stack,std::uint64_t sb,
             std::uint64_t a,void* out,std::size_t n){
    std::size_t off=0;
    if(range(a,n,ib,image.size(),off)){std::memcpy(out,image.data()+off,n);return true;}
    if(range(a,n,sb,stack.size(),off)){std::memcpy(out,stack.data()+off,n);return true;}
    return false;
}
bool writeMem(std::vector<std::uint8_t>& image,std::uint64_t ib,
              std::vector<std::uint8_t>& stack,std::uint64_t sb,
              std::uint64_t a,const void* in,std::size_t n){
    std::size_t off=0;
    if(range(a,n,ib,image.size(),off)){std::memcpy(image.data()+off,in,n);return true;}
    if(range(a,n,sb,stack.size(),off)){std::memcpy(stack.data()+off,in,n);return true;}
    return false;
}
bool fetch8(const std::vector<std::uint8_t>& im,std::uint64_t base,State& s,std::uint8_t& v){
    if(!readMem(im,base,{},0,s.rip,&v,1)) return false; ++s.rip; return true;
}
bool fetch32(const std::vector<std::uint8_t>& im,std::uint64_t base,State& s,std::uint32_t& v){
    if(!readMem(im,base,{},0,s.rip,&v,4)) return false; s.rip+=4; return true;
}
bool fetch64(const std::vector<std::uint8_t>& im,std::uint64_t base,State& s,std::uint64_t& v){
    if(!readMem(im,base,{},0,s.rip,&v,8)) return false; s.rip+=8; return true;
}
bool push(State& s,std::vector<std::uint8_t>& im,std::uint64_t ib,
          std::vector<std::uint8_t>& st,std::uint64_t sb,std::uint64_t v){
    if(s.r[4]<sb+8) return false; s.r[4]-=8; return writeMem(im,ib,st,sb,s.r[4],&v,8);
}
bool pop(State& s,const std::vector<std::uint8_t>& im,std::uint64_t ib,
         const std::vector<std::uint8_t>& st,std::uint64_t sb,std::uint64_t& v){
    if(!readMem(im,ib,st,sb,s.r[4],&v,8)) return false; s.r[4]+=8; return true;
}
void setZf(State& s,std::uint64_t v){ if(v==0)s.flags|=ZF;else s.flags&=~ZF; }
}
Result run(std::vector<std::uint8_t>& image,std::uint64_t imageBase,
           std::vector<std::uint8_t>& stack,std::uint64_t stackBase,
           std::uint64_t entry,std::uint64_t budget){
    Result out; State s; s.rip=entry;
    s.r[4]=stackBase+stack.size()-16;
    while(s.count<budget){
        const auto instruction=s.rip;
        std::uint8_t b=0;
        if(!fetch8(image,imageBase,s,b)){out.reason=Result::Reason::MemoryFault;out.detail="RIP fora da imagem executável";break;}
        std::uint8_t rex=0;
        if(b>=0x40&&b<=0x4f){rex=b;if(!fetch8(image,imageBase,s,b)){out.reason=Result::Reason::MemoryFault;out.detail="Prefixo REX truncado";break;}}
        const bool w=(rex&8)!=0;
        const unsigned rexR=(rex>>2)&1, rexB=rex&1;
        ++s.count;
        if(b==0x90) continue;
        if(b==0xf4){out.reason=Result::Reason::Halted;out.detail="HLT convidado";break;}
        if(b==0x0f){
            std::uint8_t second=0;
            if(!fetch8(image,imageBase,s,second)){out.reason=Result::Reason::MemoryFault;out.detail="Opcode 0F truncado";break;}
            if(second==0x05){out.reason=Result::Reason::UnsupportedInstruction;out.detail="SYSCALL interceptado: camada Orbis ainda não conectada";break;}
            if(second==0x84||second==0x85){
                std::uint32_t raw=0;if(!fetch32(image,imageBase,s,raw)){out.reason=Result::Reason::MemoryFault;out.detail="Jcc truncado";break;}
                const bool take=second==0x84?((s.flags&ZF)!=0):((s.flags&ZF)==0);
                if(take)s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+static_cast<std::int32_t>(raw));
                continue;
            }
            out.reason=Result::Reason::UnsupportedInstruction;out.detail="Opcode 0F não suportado";break;
        }
        if(b>=0xb8&&b<=0xbf){
            const unsigned reg=(b-0xb8)+(rexB?8:0);
            if(w){std::uint64_t imm=0;if(!fetch64(image,imageBase,s,imm)){out.reason=Result::Reason::MemoryFault;out.detail="MOV imm64 truncado";break;}s.r[reg]=imm;}
            else {std::uint32_t imm=0;if(!fetch32(image,imageBase,s,imm)){out.reason=Result::Reason::MemoryFault;out.detail="MOV imm32 truncado";break;}s.r[reg]=imm;}
            continue;
        }
        if(b>=0x50&&b<=0x57){const unsigned reg=(b-0x50)+(rexB?8:0);if(!push(s,image,imageBase,stack,stackBase,s.r[reg])){out.reason=Result::Reason::MemoryFault;out.detail="PUSH fora da stack";break;}continue;}
        if(b>=0x58&&b<=0x5f){const unsigned reg=(b-0x58)+(rexB?8:0);if(!pop(s,image,imageBase,stack,stackBase,s.r[reg])){out.reason=Result::Reason::MemoryFault;out.detail="POP fora da stack";break;}continue;}
        if(b==0xc3){std::uint64_t target=0;if(!pop(s,image,imageBase,stack,stackBase,target)){out.reason=Result::Reason::Returned;out.detail="RET sem endereço de retorno";break;}s.rip=target;if(target==0){out.reason=Result::Reason::Returned;out.detail="RET para endereço nulo";break;}continue;}
        if(b==0xeb||b==0xe9){
            std::int32_t rel=0;
            if(b==0xeb){std::uint8_t x=0;if(!fetch8(image,imageBase,s,x)){out.reason=Result::Reason::MemoryFault;out.detail="JMP curto truncado";break;}rel=static_cast<std::int8_t>(x);}
            else {std::uint32_t x=0;if(!fetch32(image,imageBase,s,x)){out.reason=Result::Reason::MemoryFault;out.detail="JMP truncado";break;}rel=static_cast<std::int32_t>(x);}
            s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+rel);continue;
        }
        if(b==0x74||b==0x75){
            std::uint8_t x=0;if(!fetch8(image,imageBase,s,x)){out.reason=Result::Reason::MemoryFault;out.detail="Jcc curto truncado";break;}
            const bool take=b==0x74?((s.flags&ZF)!=0):((s.flags&ZF)==0);
            if(take)s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+static_cast<std::int8_t>(x));continue;
        }
        if(b==0xe8){
            std::uint32_t x=0;if(!fetch32(image,imageBase,s,x)||!push(s,image,imageBase,stack,stackBase,s.rip)){out.reason=Result::Reason::MemoryFault;out.detail="CALL inválido";break;}
            s.rip=static_cast<std::uint64_t>(static_cast<std::int64_t>(s.rip)+static_cast<std::int32_t>(x));continue;
        }
        if(b==0x89||b==0x8b||b==0x31||b==0x33||b==0x01||b==0x03||b==0x29||b==0x2b||b==0x39||b==0x3b){
            std::uint8_t m=0;if(!fetch8(image,imageBase,s,m)){out.reason=Result::Reason::MemoryFault;out.detail="ModRM truncado";break;}
            if((m>>6)!=3){out.reason=Result::Reason::UnsupportedInstruction;out.detail="Operandos de memória ainda não implementados";break;}
            const unsigned reg=((m>>3)&7)+(rexR?8:0), rm=(m&7)+(rexB?8:0);
            const unsigned dst=(b==0x8b||b==0x33||b==0x03||b==0x2b||b==0x3b)?reg:rm;
            const unsigned src=(dst==reg)?rm:reg;
            const std::uint64_t mask=w?~0ULL:0xffffffffULL;
            const std::uint64_t a=s.r[dst]&mask, c=s.r[src]&mask;
            if(b==0x89||b==0x8b)s.r[dst]=w?c:static_cast<std::uint32_t>(c);
            else if(b==0x31||b==0x33){s.r[dst]=(a^c)&mask;setZf(s,s.r[dst]);}
            else if(b==0x01||b==0x03){s.r[dst]=(a+c)&mask;setZf(s,s.r[dst]);}
            else if(b==0x29||b==0x2b){s.r[dst]=(a-c)&mask;setZf(s,s.r[dst]);}
            else setZf(s,a-c);
            continue;
        }
        out.reason=Result::Reason::UnsupportedInstruction;
        out.detail="Instrução x86-64 não implementada neste interpretador inicial";
        (void)instruction;
        break;
    }
    if(s.count>=budget){out.reason=Result::Reason::InstructionBudget;out.detail="Limite de instruções atingido";}
    out.instructions=s.count;out.rip=s.rip;return out;
}
const char* reasonName(Result::Reason r){
    switch(r){case Result::Reason::Halted:return "HALTED";case Result::Reason::Returned:return "RETURNED";case Result::Reason::UnsupportedInstruction:return "UNSUPPORTED";case Result::Reason::MemoryFault:return "MEMORY_FAULT";case Result::Reason::InstructionBudget:return "BUDGET";}return "UNKNOWN";
}
}
