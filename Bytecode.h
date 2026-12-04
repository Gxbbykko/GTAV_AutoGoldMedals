#pragma once
#include "GameProfile.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace agm {
inline constexpr std::size_t CaptureSize = 396, PatchOffset = 0x7A, PatchSize = 112;
inline constexpr std::size_t RoundedPatchOffset = 0x05, RoundedPatchSize = 229;
inline constexpr std::size_t ComparatorOffset = 0x3A7A, ComparatorSize = 202;
using ComparatorCapture = std::array<std::uint8_t, ComparatorSize>;
using Capture = std::array<std::uint8_t, CaptureSize>;
enum class BytecodeState { Unknown, Original, LegacyPatched, Normalized, CheckpointNormalized, ExactLimitNormalized, RoundedTimeNormalized };
BytecodeState Classify(const Capture&) noexcept;
std::string_view ToString(BytecodeState) noexcept;
const Capture& OriginalReference() noexcept;
const Capture& CheckpointReference() noexcept;
const Capture& RoundedReference() noexcept;
const Capture& ExactLimitReference() noexcept;
const ComparatorCapture& OriginalComparator() noexcept;
const ComparatorCapture& ExactComparator() noexcept;
bool ComparatorMatches(BytecodeState, const ComparatorCapture&) noexcept;
// Shared dispatch: references always follow the verified executable profile.
BytecodeState Classify(const GameProfile&, const Capture&) noexcept;
const Capture& OriginalReference(const GameProfile&) noexcept;
const Capture& RoundedReference(const GameProfile&) noexcept;
const ComparatorCapture& OriginalComparator(const GameProfile&) noexcept;
bool ComparatorMatches(const GameProfile&, BytecodeState, const ComparatorCapture&) noexcept;
} // namespace agm