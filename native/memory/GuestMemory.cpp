#include "GuestMemory.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <iterator>
#include <utility>

namespace OrbisGuestMemory {
bool AddressSpace::map(std::uint64_t base, std::vector<std::uint8_t> bytes,
                       std::uint8_t permissions, std::string& error) {
    error.clear();
    if (bytes.empty() || (permissions & (Read|Write|Execute)) == 0 ||
        base > std::numeric_limits<std::uint64_t>::max() - bytes.size()) {
        error="Região de memória inválida."; return false;
    }
    const auto end=base+bytes.size();
    auto it=std::lower_bound(regions_.begin(),regions_.end(),base,
        [](const Region& r,std::uint64_t value){return r.base<value;});
    if ((it!=regions_.end() && end>it->base) ||
        (it!=regions_.begin() && std::prev(it)->end()>base)) {
        error="Regiões de memória convidada sobrepostas."; return false;
    }
    regions_.insert(it,Region{base,std::move(bytes),permissions});
    return true;
}
bool AddressSpace::mapZeroed(std::uint64_t base,std::size_t size,
                             std::uint8_t permissions,std::string& error) {
    if(size==0){error="Tamanho de região zero.";return false;}
    return map(base,std::vector<std::uint8_t>(size,0),permissions,error);
}
const Region* AddressSpace::find(std::uint64_t address) const {
    auto it=std::upper_bound(regions_.begin(),regions_.end(),address,
        [](std::uint64_t value,const Region& r){return value<r.base;});
    if(it==regions_.begin()) return nullptr;
    --it; return address<it->end()?&*it:nullptr;
}
Region* AddressSpace::find(std::uint64_t address) {
    return const_cast<Region*>(static_cast<const AddressSpace*>(this)->find(address));
}
bool AddressSpace::contains(std::uint64_t address,std::size_t size,std::uint8_t permission) const {
    if(size==0) return find(address)!=nullptr;
    if(address>std::numeric_limits<std::uint64_t>::max()-size) return false;
    auto current=address; std::size_t remaining=size;
    while(remaining){
        const auto* r=find(current);
        if(!r || (r->permissions&permission)!=permission) return false;
        const auto available=static_cast<std::size_t>(r->end()-current);
        const auto chunk=std::min(remaining,available);
        remaining-=chunk; current+=chunk;
        if(remaining && !find(current)) return false;
    }
    return true;
}
bool AddressSpace::read(std::uint64_t address,void* output,std::size_t size,std::uint8_t permission) const {
    if(!contains(address,size,permission)) return false;
    auto* dst=static_cast<std::uint8_t*>(output);
    auto current=address; std::size_t remaining=size;
    while(remaining){
        const auto* r=find(current);
        const auto offset=static_cast<std::size_t>(current-r->base);
        const auto chunk=std::min(remaining,r->bytes.size()-offset);
        std::memcpy(dst,r->bytes.data()+offset,chunk);
        dst+=chunk; current+=chunk; remaining-=chunk;
    }
    return true;
}
bool AddressSpace::write(std::uint64_t address,const void* input,std::size_t size) {
    if(!contains(address,size,Write)) return false;
    const auto* src=static_cast<const std::uint8_t*>(input);
    auto current=address; std::size_t remaining=size;
    while(remaining){
        auto* r=find(current);
        const auto offset=static_cast<std::size_t>(current-r->base);
        const auto chunk=std::min(remaining,r->bytes.size()-offset);
        std::memcpy(r->bytes.data()+offset,src,chunk);
        src+=chunk; current+=chunk; remaining-=chunk;
    }
    return true;
}
void AddressSpace::clear(){regions_.clear();}
std::size_t AddressSpace::mappedBytes() const {
    std::size_t total=0; for(const auto& r:regions_) total+=r.bytes.size(); return total;
}
}
