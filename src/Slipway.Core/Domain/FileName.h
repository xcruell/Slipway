#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace slipway
{

// Whether Windows accepts name for a file or folder. False for paths, reserved names such as "CON", and names
// that Windows would change silently, for example because of a space at the end.
[[nodiscard]] bool IsValidFileName(std::wstring_view name);

// The names in something like "a/b" or "a\b", which are folders within each other. One after the last is
// fine. Empty if one of them is not valid.
[[nodiscard]] std::optional<std::vector<std::wstring>> ReadFolderNames(std::wstring_view text);

// How many characters a user usually wants to replace when renaming: everything before the extension.
[[nodiscard]] size_t LengthWithoutExtension(std::wstring_view name, bool isFolder);

// Whether name contains all words of query, in any order. Upper and lower case do not matter.
[[nodiscard]] bool MatchesSearch(std::wstring_view name, std::wstring_view query);

} // namespace slipway
