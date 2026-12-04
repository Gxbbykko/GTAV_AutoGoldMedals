#pragma once
#include "GameProfile.h"
#include <array>
#include <string_view>

namespace agm::legacy {
inline constexpr std::wstring_view ExecutableName = L"GTA5.exe";
inline constexpr std::string_view ProfileName = "LEGACY_1.0.3889.0";
inline constexpr std::uintmax_t ExecutableSize = 47467128;
const GameProfile& Profile() noexcept;
const std::array<std::uint8_t, 32>& ExecutableSha256() noexcept;
} // namespace agm::legacy