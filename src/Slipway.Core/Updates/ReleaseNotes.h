#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "Slipway.Core/Domain/VersionNumber.h"

namespace slipway
{

// What a version has brought, for the user.
struct ReleaseNotes
{
    VersionNumber version;
    // One or two sentences each.
    std::vector<std::wstring> changes;

    [[nodiscard]] bool operator==(const ReleaseNotes&) const = default;
};

// Every version is a line such as "# 1.2.0", and every change one that begins with "- ". An indented line
// goes on with the change above. Anything else is a mistake of the program and throws.
[[nodiscard]] std::vector<ReleaseNotes> ParseReleaseNotes(std::wstring_view text);

// Of a program that brings files such as "en.md" in this folder. languageTag is that of a language, for
// example "de-DE". English takes the place of missing languages. Empty if there are none at all.
[[nodiscard]] std::vector<ReleaseNotes> ReadReleaseNotes(const std::filesystem::path& folder,
                                                         std::wstring_view languageTag);

// Where the program has them.
[[nodiscard]] std::filesystem::path ReleaseNotesDirectory();

// Whether the user has not seen this version yet, although the program was there before. seen may be empty,
// because older versions did not remember it.
[[nodiscard]] bool IsNewToUser(std::wstring_view seen, std::wstring_view current, bool isFirstStart);

} // namespace slipway
