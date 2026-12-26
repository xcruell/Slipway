#pragma once

#include <compare>
#include <optional>
#include <string>
#include <string_view>

namespace slipway
{

// A version of a program, such as 0.1.0.
struct VersionNumber
{
    unsigned majorPart{};
    unsigned minorPart{};
    unsigned patchPart{};

    // Accepts "0.1.0" and "v0.1.0", and nothing else.
    [[nodiscard]] static std::optional<VersionNumber> Parse(std::wstring_view text);
    [[nodiscard]] std::wstring Text() const;

    auto operator<=>(const VersionNumber&) const = default;
};

} // namespace slipway
