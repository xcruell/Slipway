#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace slipway
{

// The images that come with the program: whatever lies in the folder backgrounds next to the program. The
// settings refer to them by name, because the program folder may change with every version.
[[nodiscard]] std::filesystem::path BackgroundDirectory();

struct ShippedBackground
{
    std::wstring name;
    std::filesystem::path path;
    // What the settings contain if the user has chosen this one.
    std::wstring setting;
};

// Sorted by name. Empty if the folder does not exist.
[[nodiscard]] std::vector<ShippedBackground> FindShippedBackgrounds(const std::filesystem::path& folder);

// The file that an entry of the settings stands for, no matter whether it was shipped or chosen.
[[nodiscard]] std::filesystem::path ResolveBackground(const std::wstring& setting,
                                                      const std::filesystem::path& folder);

} // namespace slipway
