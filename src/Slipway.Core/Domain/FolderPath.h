#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Slipway.Core/Domain/Result.h"

namespace slipway
{

// An absolute, normalized folder path such as C:\Users, \\server\share or \\server, which contains the
// shares. Says nothing about whether it exists.
class FolderPath
{
public:
    // Accepts what users type: quotes, environment variables, slashes, a missing or extra backslash.
    [[nodiscard]] static Result<FolderPath> Parse(std::wstring_view input);

    [[nodiscard]] const std::wstring& Text() const noexcept;
    // The last part, or the whole path for a drive or server.
    [[nodiscard]] std::wstring Name() const;
    // Empty for a drive or server.
    [[nodiscard]] std::optional<FolderPath> Parent() const;
    // The drive or server, every folder on the way, and this folder itself.
    [[nodiscard]] std::vector<FolderPath> Trail() const;
    // The folder directly in above that leads to this one. Empty if this one does not lie below it.
    [[nodiscard]] std::optional<FolderPath> StepBelow(const FolderPath& above) const;
    // Full path of an entry in this folder.
    [[nodiscard]] std::wstring PathOf(std::wstring_view entryName) const;
    [[nodiscard]] FolderPath Child(std::wstring_view folderName) const;

    [[nodiscard]] bool operator==(const FolderPath&) const = default;

private:
    explicit FolderPath(std::wstring text);

    std::wstring m_text;
};

// The last part of the path of a file or folder.
[[nodiscard]] std::wstring NameIn(const std::wstring& path);

// Like Windows, ignores upper and lower case.
[[nodiscard]] bool IsSamePath(std::wstring_view left, std::wstring_view right) noexcept;

// Whether path is folder itself, or lies somewhere below it. Both are absolute and normalized.
[[nodiscard]] bool IsInside(std::wstring_view path, std::wstring_view folder);

// The order for sets of paths. Ignores upper and lower case as well.
struct PathLess
{
    using is_transparent = void;
    [[nodiscard]] bool operator()(std::wstring_view left, std::wstring_view right) const noexcept;
};

// The drive or share of an absolute, normalized path, such as C:\ or \\server\share. For a server, the
// server.
[[nodiscard]] std::wstring_view RootOf(std::wstring_view path);

// Whether the path is a drive, share or server. Those can be opened, but not deleted, moved or renamed.
[[nodiscard]] bool IsRoot(std::wstring_view path);

// Whether the path is \\server. It contains nothing but shares, and nothing can be created there.
[[nodiscard]] bool IsServer(std::wstring_view path);

// Adds the \\?\ prefix, which lifts the length limit of MAX_PATH. path must be absolute and normalized.
[[nodiscard]] std::wstring ToExtendedPath(std::wstring_view path);

} // namespace slipway
