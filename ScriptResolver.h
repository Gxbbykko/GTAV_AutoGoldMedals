#pragma once
#include "Bytecode.h"
#include "GameProfile.h"
namespace agm {
enum class ResolveStatus { Idle, Unique, Rejected, Ambiguous, Unreadable };
struct Result {
    ResolveStatus status{ResolveStatus::Idle};
    std::uintptr_t program{}, slot{}, page{};
    BytecodeState state{BytecodeState::Unknown};
    std::uint32_t field5C{};
    std::uintptr_t page2{};
    bool operator==(const Result&) const = default;
};
Result Resolve(std::uintptr_t module, const GameProfile&) noexcept;
}