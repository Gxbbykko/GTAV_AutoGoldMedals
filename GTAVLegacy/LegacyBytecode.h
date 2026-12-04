#pragma once
#include "Bytecode.h"

namespace agm::legacy {
inline constexpr std::string_view OriginalCodeSha256 = "2af1e0dc69131b6bc9986f10e49bfb7263803499ae0f98d28608df523bcbdbb7";
inline constexpr std::string_view RoundedCodeSha256 = "c1a3c656eea258940f38a9a2616360ff99fc3671c30c7c1999bc0a961b473504";
const Capture& OriginalReference() noexcept;
const Capture& RoundedReference() noexcept;
const ComparatorCapture& OriginalComparator() noexcept;
BytecodeState Classify(const Capture&) noexcept;
bool ComparatorMatches(BytecodeState, const ComparatorCapture&) noexcept;
} // namespace agm::legacy