#include "Bytecode.h"
#include "PatchManager.h"
#include "GTAVLegacy/LegacyProfile.h"
#include "GTAVLegacy/LegacyBytecode.h"
#include <iostream>
int main() {
    using namespace agm;
    if (Classify(OriginalReference()) != BytecodeState::Original) return 1;
    if (Classify(CheckpointReference()) != BytecodeState::CheckpointNormalized) return 2;
    auto modified = OriginalReference(); modified[0] ^= 1;
    if (Classify(modified) != BytecodeState::Unknown) return 3;
    if (Classify(ExactLimitReference()) != BytecodeState::ExactLimitNormalized) return 6;
    if (!ComparatorMatches(BytecodeState::ExactLimitNormalized,ExactComparator())) return 7;
    if (ComparatorMatches(BytecodeState::ExactLimitNormalized,OriginalComparator())) return 8;
    if (ComparatorMatches(BytecodeState::Original,ExactComparator())) return 9;
    for (std::size_t i=0;i<CaptureSize;++i) if ((i<PatchOffset || i>=PatchOffset+PatchSize) && ExactLimitReference()[i]!=OriginalReference()[i]) return 10;
    if (Classify(RoundedReference()) != BytecodeState::RoundedTimeNormalized) return 18;
    if (!ComparatorMatches(BytecodeState::RoundedTimeNormalized, OriginalComparator())) return 19;
    if (ComparatorMatches(BytecodeState::RoundedTimeNormalized, ExactComparator())) return 20;
    for (std::size_t i=0;i<CaptureSize;++i)
        if ((i<RoundedPatchOffset || i>=RoundedPatchOffset+RoundedPatchSize) && RoundedReference()[i]!=OriginalReference()[i]) return 21;
    auto corrupted=RoundedReference(); corrupted[RoundedPatchOffset+10]^=1;
    if (Classify(corrupted)!=BytecodeState::Unknown) return 22;
    unsigned differences = 0;
    for (std::size_t i = 0; i < CaptureSize; ++i) {
        if (OriginalReference()[i] != CheckpointReference()[i]) {
            ++differences;
            if (i < PatchOffset || i >= PatchOffset + PatchSize) return 4;
        }
    }
    if (differences != 102) return 5;
    // Auto installer state machine: no attempt on idle, ambiguous, inactive, already patched,
    // or a single observation; one attempt per stable original state; detect replacements.
    AutoInstallGate gate;
    Result idle{};
    Result a{ResolveStatus::Unique,0x10000,0x20000,0x30000,BytecodeState::Original,2,0x40000};
    if(gate.Observe(idle) || gate.Observe(idle) || gate.Observe(a) || !gate.Observe(a) || gate.Observe(a)) return 11;
    auto done=a; done.state=BytecodeState::RoundedTimeNormalized;
    if(gate.Observe(done) || gate.Observe(done)) return 12;
    auto inactive=a; inactive.field5C=1;
    if(gate.Observe(inactive) || gate.Observe(inactive)) return 13;
    auto ambiguous=a; ambiguous.status=ResolveStatus::Ambiguous;
    if(gate.Observe(ambiguous) || gate.Observe(ambiguous)) return 14;
    auto next=a; next.program=0x50000;
    if(gate.Observe(next) || !gate.Observe(next) || gate.Observe(next)) return 15;
    if(gate.Observe(idle) || gate.Observe(next) || !gate.Observe(next)) return 16;
    gate.Block();
    if(!gate.Blocked() || gate.Observe(idle) || gate.Observe(a) || gate.Observe(a)) return 17;
    const auto& lp=legacy::Profile();
    if(lp.edition!=Edition::Legacy || lp.arrayRva!=0x02E98000 || lp.registeredVtableRva!=0x01BB06C0 || lp.codeSize!=61861) return 23;
    for(const auto* profile : {&Enhanced1158,&lp}) {
        const auto& o=OriginalReference(*profile); const auto& r=RoundedReference(*profile);
        const auto& c=OriginalComparator(*profile);
        if(Classify(*profile,o)!=BytecodeState::Original || Classify(*profile,r)!=BytecodeState::RoundedTimeNormalized) return 24;
        if(!ComparatorMatches(*profile,BytecodeState::Original,c) || !ComparatorMatches(*profile,BytecodeState::RoundedTimeNormalized,c)) return 25;
        for(std::size_t i=0;i<CaptureSize;++i) if((i<RoundedPatchOffset || i>=RoundedPatchOffset+RoundedPatchSize) && o[i]!=r[i]) return 26;
        auto bad=r; bad[6]^=1; if(Classify(*profile,bad)!=BytecodeState::Unknown) return 27;
    }
    if(Classify(lp,OriginalReference(Enhanced1158))!=BytecodeState::Unknown || Classify(Enhanced1158,RoundedReference(lp))!=BytecodeState::Unknown) return 28;
    if(ComparatorMatches(lp,BytecodeState::Original,OriginalComparator(Enhanced1158)) || ComparatorMatches(Enhanced1158,BytecodeState::Original,OriginalComparator(lp))) return 29;
    std::cout << "PASS: both edition profiles dispatch distinct bytecode and reject cross-edition references\n";
    std::cout << "PASS: original, v3.3, historical exact-limit and rounded reference classification; mixed-pair rejection; bounded page-3 changes; auto-install lifecycle and stop latch\n";
    return 0;
}