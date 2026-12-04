#pragma once
#include <cstdint>
#include <cstddef>
#include <span>
#include <string_view>
namespace agm {
enum class Edition { Enhanced, Legacy };
struct GameProfile {
    std::uintptr_t arrayRva, registeredVtableRva;
    std::size_t arraySize;
    std::uint32_t scriptHash, codeSize, nativeCount;
    Edition edition;
};
inline constexpr GameProfile Enhanced1158{0x03ED0000, 0x02610E30, 0x4000, 0xF827D5AB, 61861, 152, Edition::Enhanced};
const GameProfile* VerifyExecutable() noexcept;
std::string_view ProfileName(const GameProfile&) noexcept;
// Used by the Legacy resolver to preserve L04 full-code verification.
bool VerifyLegacyCode(std::span<const std::uint8_t> code, bool normalized) noexcept;
}