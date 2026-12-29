#pragma once

#include <filesystem>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace slipway
{

// The folder of the current user, for example C:\Users\Name.
[[nodiscard]] std::filesystem::path UserDirectory();

// Where Windows stores the network locations of the current user. May not exist.
[[nodiscard]] std::filesystem::path NetworkLocationsDirectory();

// Where Windows stores shortcuts to recently used files.
[[nodiscard]] std::filesystem::path RecentDirectory();

// The desktop of the current user, and the one that all users share.
[[nodiscard]] std::vector<std::filesystem::path> DesktopDirectories();

enum class SpecialFolder
{
    Home,
    Desktop,
    Documents,
    Downloads,
    Music,
    Pictures,
    Videos,
};

// Which folder of the user this is, wherever they moved it. Empty for all other folders.
[[nodiscard]] std::optional<SpecialFolder> IdentifySpecialFolder(std::wstring_view path);

// The folders that Windows shows under "This PC", in the same order. They may not exist.
[[nodiscard]] std::vector<std::pair<SpecialFolder, std::filesystem::path>> ComputerFolders();

} // namespace slipway
