#include "Slipway.Core/Domain/VersionNumber.h"

#include <format>
#include <regex>

namespace slipway
{

std::optional<VersionNumber> VersionNumber::Parse(std::wstring_view text)
{
    // The length limit keeps the numbers within their type.
    static const std::wregex pattern{LR"(v?(\d{1,6})\.(\d{1,6})\.(\d{1,6}))"};
    const std::wstring copy{text};
    std::wsmatch parts;
    if (!std::regex_match(copy, parts, pattern))
    {
        return std::nullopt;
    }
    const auto number = [&](size_t index) { return static_cast<unsigned>(std::stoul(parts[index])); };
    return VersionNumber{number(1), number(2), number(3)};
}

std::wstring VersionNumber::Text() const
{
    return std::format(L"{}.{}.{}", majorPart, minorPart, patchPart);
}

} // namespace slipway
