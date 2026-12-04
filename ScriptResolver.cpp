#include "ScriptResolver.h"
#include <Windows.h>
#include <Psapi.h>
#include <array>
#include <cstring>
#include <algorithm>
namespace agm {
namespace {
static_assert(sizeof(std::uintptr_t)==8);
// ReadProcessMemory against the current process safely rejects stale/unreadable addresses.
template<class T> bool Read(std::uintptr_t a, T& out) noexcept {
    SIZE_T got{};
    return a>=0x10000 && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(a),&out,sizeof(out),&got) && got==sizeof(out);
}
template<class T, std::size_t N> T Field(const std::array<std::uint8_t,N>& a,std::size_t off) noexcept {
    T v{}; std::memcpy(&v,a.data()+off,sizeof(v)); return v;
}
bool ReadBytes(std::uintptr_t a, std::span<std::uint8_t> out) noexcept {
    SIZE_T got{};
    return a>=0x10000 && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(a),out.data(),out.size(),&got) && got==out.size();
}
bool LegacyFullCodeMatches(const GameProfile& p, const std::array<std::uintptr_t,4>& pages, BytecodeState state) noexcept {
    if(p.edition!=Edition::Legacy) return true;
    if(state!=BytecodeState::Original && state!=BytecodeState::RoundedTimeNormalized) return false;
    std::array<std::uint8_t,61861> code{};
    if(p.codeSize!=code.size()) return false;
    std::span<std::uint8_t> bytes(code);
    for(std::size_t i=0;i<pages.size();++i) {
        for(std::size_t j=0;j<i;++j) if(pages[i]==pages[j]) return false;
        const auto offset=i*0x4000;
        if(!ReadBytes(pages[i],bytes.subspan(offset,std::min<std::size_t>(0x4000,bytes.size()-offset)))) return false;
    }
    return VerifyLegacyCode(code,state==BytecodeState::RoundedTimeNormalized);
}
bool Readable(std::uintptr_t a) noexcept {
    MEMORY_BASIC_INFORMATION m{};
    if(!VirtualQuery(reinterpret_cast<const void*>(a),&m,sizeof(m)) || m.State!=MEM_COMMIT || (m.Protect&(PAGE_GUARD|PAGE_NOCACHE|PAGE_WRITECOMBINE))) return false;
    switch(m.Protect&0xff) { case PAGE_READONLY: case PAGE_READWRITE: case PAGE_WRITECOPY: case PAGE_EXECUTE_READ: case PAGE_EXECUTE_READWRITE: case PAGE_EXECUTE_WRITECOPY: return true; default: return false; }
}
}
Result Resolve(std::uintptr_t module,const GameProfile& profile) noexcept {
    MODULEINFO info{};
    if(!GetModuleInformation(GetCurrentProcess(),reinterpret_cast<HMODULE>(module),&info,sizeof(info)) ||
       profile.arrayRva>info.SizeOfImage || profile.arraySize>info.SizeOfImage-profile.arrayRva || profile.arraySize!=0x4000) return {ResolveStatus::Unreadable};
    std::array<std::uintptr_t,0x4000/8> slots{};
    const auto base=module+profile.arrayRva;
    if(!Read(base,slots)) return {ResolveStatus::Unreadable};
    unsigned hits=0,rejected=0; Result result{};
    for(std::size_t i=0;i<slots.size();++i) {
        const auto program=slots[i];
        if(program<0x10000 || (program&7)) continue;
        std::array<std::uint8_t,128> header{}, again{};
        if(!Read(program,header) || Field<std::uint32_t>(header,0x58)!=profile.scriptHash) continue;
        const auto name=Field<std::uintptr_t>(header,0x60), table=Field<std::uintptr_t>(header,0x10);
        const auto field=Field<std::uint32_t>(header,0x5C);
        if(Field<std::uintptr_t>(header,0)!=module+profile.registeredVtableRva || Field<std::uint32_t>(header,0x1C)!=profile.codeSize || Field<std::uint32_t>(header,0x2C)!=profile.nativeCount || !field || (profile.edition==Edition::Legacy && field!=1 && field!=2) || name<32 || table!=name-32) { ++rejected; continue; }
        std::array<std::uintptr_t,4> pages{}, pagesAgain{};
        constexpr char wanted[]="mission_stat_watcher";
        std::array<char,sizeof(wanted)> label{};
        if(!Read(table,pages) || !Read(name,label) || std::memcmp(label.data(),wanted,sizeof(wanted))!=0) { ++rejected; continue; }
        bool valid=true; for(auto page:pages) if(page<0x10000 || (page&7) || !Readable(page)) valid=false;
        Capture code{}, codeAgain{}; ComparatorCapture comparator{}, comparatorAgain{}; std::uintptr_t slotAgain{};
        const auto slot=base+i*8;
        if(!valid || !Read(pages[3],code) || !Read(pages[2]+ComparatorOffset,comparator) ||
           !ComparatorMatches(profile,Classify(profile,code),comparator) ||
           !LegacyFullCodeMatches(profile,pages,Classify(profile,code)) ||
           !Read(slot,slotAgain) || slotAgain!=program || !Read(program,again) || again!=header ||
           !Read(table,pagesAgain) || pagesAgain!=pages || !Read(pages[3],codeAgain) || codeAgain!=code ||
           !Read(pages[2]+ComparatorOffset,comparatorAgain) || comparatorAgain!=comparator) { ++rejected; continue; }
        ++hits; result={ResolveStatus::Unique,program,slot,pages[3],Classify(profile,code),field,pages[2]};
    }
    if(rejected) return {ResolveStatus::Rejected};
    if(hits>1) return {ResolveStatus::Ambiguous};
    return result;
}
}