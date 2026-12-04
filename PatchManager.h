#pragma once
#include "ScriptResolver.h"
namespace agm {
// Repeated ownership observations reduce stale candidates; they do not prove VM quiescence.
// This small state machine is portable and exercised by BytecodeTests.cpp.
class AutoInstallGate {
    Result observed_{};
    bool seen_{false}, attempted_{false}, blocked_{false};
public:
    bool Observe(const Result& current) noexcept {
        if (blocked_) return false;
        if (!seen_ || current != observed_) {
            observed_=current; seen_=true; attempted_=false;
            return false;
        }
        if (attempted_ || current.status!=ResolveStatus::Unique ||
            current.state!=BytecodeState::Original || current.field5C!=2) return false;
        attempted_=true;
        return true;
    }
    void Block() noexcept { blocked_=true; }
    bool Blocked() const noexcept { return blocked_; }
};
enum class PatchResult { Applied, AlreadyApplied, NotReady, Stale, NotWritable, FailedNoWrite, PartialOrUnverified };
const char* ToString(PatchResult) noexcept;
// Experimental: ownership checks are not a VM synchronization primitive.
PatchResult ApplyValidated(std::uintptr_t module, const GameProfile&, const Result& expected) noexcept;
}