#include "PatchManager.h"
#include <Windows.h>
#include <cstring>
#include <limits>
namespace agm {
namespace {
template<class T> bool Read(std::uintptr_t address,T& out) noexcept {
    SIZE_T got{};
    return address>=0x10000 && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),&out,sizeof(out),&got) && got==sizeof(out);
}
template<class T,std::size_t N> T Field(const std::array<std::uint8_t,N>& a,std::size_t offset) noexcept {
    T v{}; std::memcpy(&v,a.data()+offset,sizeof(v)); return v;
}
bool Writable(std::uintptr_t address,std::size_t size) noexcept {
    MEMORY_BASIC_INFORMATION m{};
    if (!VirtualQuery(reinterpret_cast<const void*>(address),&m,sizeof(m)) ||
        m.State!=MEM_COMMIT || m.Type!=MEM_PRIVATE || m.Protect!=PAGE_READWRITE) return false;
    const auto start=reinterpret_cast<std::uintptr_t>(m.BaseAddress);
    return address>=start && size<=m.RegionSize && address-start<=m.RegionSize-size;
}
// Check ownership without classifying the deliberately transitional bytecode pair.
// This reduces races but cannot exclude them or establish a VM safe point.
bool SameOwner(std::uintptr_t module,const GameProfile& p,const Result& r) noexcept {
    std::uintptr_t owner{};
    std::array<std::uint8_t,128> h{};
    std::array<std::uintptr_t,4> pages{};
    constexpr char wanted[]="mission_stat_watcher";
    std::array<char,sizeof(wanted)> name{};
    if (!Read(r.slot,owner) || owner!=r.program || !Read(owner,h)) return false;
    const auto table=Field<std::uintptr_t>(h,0x10), label=Field<std::uintptr_t>(h,0x60);
    return Field<std::uintptr_t>(h,0)==module+p.registeredVtableRva &&
        Field<std::uint32_t>(h,0x58)==p.scriptHash && Field<std::uint32_t>(h,0x1C)==p.codeSize &&
        Field<std::uint32_t>(h,0x2C)==p.nativeCount && Field<std::uint32_t>(h,0x5C)==r.field5C &&
        r.field5C==2 && label>=32 && table==label-32 && Read(label,name) &&
        std::memcmp(name.data(),wanted,sizeof(wanted))==0 && Read(table,pages) &&
        pages[2]==r.page2 && pages[3]==r.page && Read(r.slot,owner) && owner==r.program;
}
enum class WriteResult { Done, None, Uncertain };
WriteResult Write(std::uintptr_t address,const std::uint8_t* bytes,std::size_t size) noexcept {
    SIZE_T written{};
    const BOOL ok=WriteProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),bytes,size,&written);
    if(ok && written==size) return WriteResult::Done;
    return written==0 ? WriteResult::None : WriteResult::Uncertain;
}
}
const char* ToString(PatchResult r) noexcept {
    switch(r) {
    case PatchResult::Applied: return "APPLIED_VERIFIED";
    case PatchResult::AlreadyApplied: return "ALREADY_APPLIED_NO_WRITE";
    case PatchResult::NotReady: return "NOT_READY_NO_WRITE";
    case PatchResult::Stale: return "STALE_NO_WRITE";
    case PatchResult::NotWritable: return "NOT_WRITABLE_NO_WRITE";
    case PatchResult::FailedNoWrite: return "WRITE_FAILED_NO_BYTES_REPORTED";
    default: return "PARTIAL_OR_UNVERIFIED_STOP";
    }
}
PatchResult ApplyValidated(std::uintptr_t module,const GameProfile& p,const Result& expected) noexcept {
    constexpr auto target=BytecodeState::RoundedTimeNormalized;
    if(expected.status!=ResolveStatus::Unique || expected.field5C!=2) return PatchResult::NotReady;
    if(Resolve(module,p)!=expected) return PatchResult::Stale;
    if(expected.state==target) return PatchResult::AlreadyApplied;
    if(expected.state!=BytecodeState::Original) return PatchResult::NotReady;
    const auto p2=expected.page2+ComparatorOffset, p3=expected.page+RoundedPatchOffset;
    if(!Writable(p3,RoundedPatchSize)) return PatchResult::NotWritable;
    Capture before{}; ComparatorCapture comp{};
    if(!SameOwner(module,p,expected) || !Read(expected.page,before) || before!=OriginalReference(p) ||
       !Read(p2,comp) || comp!=OriginalComparator(p) || !SameOwner(module,p,expected)) return PatchResult::Stale;
    // One bounded write, with the original strict comparator left untouched.
    // Ownership checks are not a VM safe point. Stop on any uncertain write.
    const auto w=Write(p3,RoundedReference(p).data()+RoundedPatchOffset,RoundedPatchSize);
    if(w!=WriteResult::Done) return w==WriteResult::None ? PatchResult::FailedNoWrite : PatchResult::PartialOrUnverified;
    auto wanted=expected; wanted.state=target;
    return Resolve(module,p)==wanted ? PatchResult::Applied : PatchResult::PartialOrUnverified;
}
}