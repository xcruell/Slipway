#pragma once

#include <filesystem>
#include <span>
#include <string>

#include "Slipway.Core/Domain/Result.h"

namespace slipway
{

// Copies of images that the user has chosen as icons, or that come from websites. They stay the same even if
// the original changes or disappears. Everything is saved again as PNG, and never larger than an icon needs.
class IconStore
{
public:
    explicit IconStore(std::filesystem::path folder);

    // Returns the name under which the image can be found again. Needs COM on the calling thread.
    [[nodiscard]] Result<std::wstring> Keep(std::span<const char> image) const;
    [[nodiscard]] Result<std::wstring> KeepFile(const std::wstring& path) const;

    // The file may be missing, for example after the settings were copied to another computer.
    [[nodiscard]] std::wstring PathOf(const std::wstring& name) const;
    [[nodiscard]] bool Contains(const std::wstring& name) const;

private:
    std::filesystem::path m_folder;
};

} // namespace slipway
