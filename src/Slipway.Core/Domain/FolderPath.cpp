#include "Slipway.Core/Domain/FolderPath.h"

#include <algorithm>

#include <Windows.h>
#include <wil/result.h>
#include <wil/stl.h>
#include <wil/win32_helpers.h>

namespace slipway
{

namespace
{

constexpr std::wstring_view ExtendedPrefix = L"\\\\?\\";
constexpr std::wstring_view ExtendedUncPrefix = L"\\\\?\\UNC\\";

std::wstring_view Trim(std::wstring_view text)
{
    constexpr std::wstring_view Ignored = L" \t\r\n\"";
    const size_t first = text.find_first_not_of(Ignored);
    if (first == std::wstring_view::npos)
    {
        return {};
    }
    return text.substr(first, text.find_last_not_of(Ignored) - first + 1);
}

std::wstring RemoveExtendedPrefix(std::wstring path)
{
    if (path.starts_with(ExtendedUncPrefix))
    {
        return L"\\\\" + path.substr(ExtendedUncPrefix.size());
    }
    if (path.starts_with(ExtendedPrefix))
    {
        return path.substr(ExtendedPrefix.size());
    }
    return path;
}

bool StartsWithDrive(std::wstring_view path)
{
    return path.size() >= 2 && path[1] == L':' &&
           ((path[0] >= L'A' && path[0] <= L'Z') || (path[0] >= L'a' && path[0] <= L'z'));
}

// Length of "C:\", "\\server\share" or "\\server". 0 if the path has no complete root.
size_t RootLength(std::wstring_view path)
{
    if (StartsWithDrive(path))
    {
        return path.size() >= 3 && path[2] == L'\\' ? 3 : 0;
    }
    // \\.\ addresses devices, not folders.
    if (!path.starts_with(L"\\\\") || path.starts_with(L"\\\\.\\"))
    {
        return 0;
    }
    const size_t serverEnd = std::min(path.find(L'\\', 2), path.size());
    if (path.substr(2, serverEnd - 2).find_first_not_of(L'.') == std::wstring_view::npos)
    {
        return 0;
    }
    return serverEnd + 1 >= path.size() ? serverEnd : std::min(path.find(L'\\', serverEnd + 1), path.size());
}

// Resolves "." and "..", without checking whether the path exists.
std::wstring FullPath(const std::wstring& path)
{
    const DWORD capacity = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
    THROW_LAST_ERROR_IF(capacity == 0);
    std::wstring result(capacity, L'\0');
    const DWORD length = GetFullPathNameW(path.c_str(), capacity, result.data(), nullptr);
    THROW_LAST_ERROR_IF(length == 0);
    THROW_HR_IF(E_UNEXPECTED, length >= capacity);
    result.resize(length);
    return result;
}

} // namespace

FolderPath::FolderPath(std::wstring text) : m_text{std::move(text)} {}

Result<FolderPath> FolderPath::Parse(std::wstring_view input)
{
    const auto invalid = [&] { return FileError::FromWin32(ERROR_INVALID_NAME, std::wstring{input}); };

    std::wstring path;
    THROW_IF_FAILED(wil::ExpandEnvironmentStringsW(std::wstring{Trim(input)}.c_str(), path));
    std::ranges::replace(path, L'/', L'\\');
    path = RemoveExtendedPrefix(std::move(path));
    if (StartsWithDrive(path) && path.size() == 2)
    {
        // "D:" alone would mean the current folder of drive D.
        path += L'\\';
    }
    if (path.find_first_of(L"<>|?*\"") != std::wstring::npos || RootLength(path) == 0)
    {
        return invalid();
    }

    std::wstring normalized = FullPath(path);
    if (RootLength(normalized) == 0)
    {
        return invalid();
    }
    while (normalized.size() > RootLength(normalized) && normalized.back() == L'\\')
    {
        normalized.pop_back();
    }
    if (StartsWithDrive(normalized))
    {
        normalized[0] = static_cast<wchar_t>(towupper(normalized[0]));
    }
    return FolderPath{std::move(normalized)};
}

const std::wstring& FolderPath::Text() const noexcept
{
    return m_text;
}

std::wstring FolderPath::Name() const
{
    return Parent() ? NameIn(m_text) : m_text;
}

std::optional<FolderPath> FolderPath::Parent() const
{
    const size_t rootLength = RootLength(m_text);
    if (m_text.size() == rootLength)
    {
        // A share lies on its server.
        return StartsWithDrive(m_text) || IsServer(m_text)
                   ? std::nullopt
                   : std::optional{FolderPath{m_text.substr(0, m_text.rfind(L'\\'))}};
    }
    return FolderPath{m_text.substr(0, std::max(m_text.rfind(L'\\'), rootLength))};
}

std::vector<FolderPath> FolderPath::Trail() const
{
    std::vector<FolderPath> trail{*this};
    while (auto parent = trail.back().Parent())
    {
        trail.push_back(std::move(*parent));
    }
    std::ranges::reverse(trail);
    return trail;
}

std::optional<FolderPath> FolderPath::StepBelow(const FolderPath& above) const
{
    const std::vector<FolderPath> trail = Trail();
    const auto place = std::ranges::find_if(
        trail, [&](const FolderPath& folder) { return IsSamePath(folder.Text(), above.Text()); });
    // This folder itself has nothing below.
    return trail.end() - place < 2 ? std::nullopt : std::optional{*(place + 1)};
}

std::wstring FolderPath::PathOf(std::wstring_view entryName) const
{
    std::wstring path = m_text;
    if (path.back() != L'\\')
    {
        path += L'\\';
    }
    path += entryName;
    return path;
}

FolderPath FolderPath::Child(std::wstring_view folderName) const
{
    return FolderPath{PathOf(folderName)};
}

std::wstring NameIn(const std::wstring& path)
{
    return path.substr(path.rfind(L'\\') + 1);
}

bool IsSamePath(std::wstring_view left, std::wstring_view right) noexcept
{
    return CompareStringOrdinal(left.data(), static_cast<int>(left.size()), right.data(),
                                static_cast<int>(right.size()), TRUE) == CSTR_EQUAL;
}

bool IsInside(std::wstring_view path, std::wstring_view folder)
{
    if (!IsSamePath(path.substr(0, folder.size()), folder))
    {
        return false;
    }
    // C:\Musical does not lie in C:\Music. A drive already ends with a backslash.
    return path.size() == folder.size() || folder.ends_with(L'\\') || path[folder.size()] == L'\\';
}

bool PathLess::operator()(std::wstring_view left, std::wstring_view right) const noexcept
{
    return CompareStringOrdinal(left.data(), static_cast<int>(left.size()), right.data(),
                                static_cast<int>(right.size()), TRUE) == CSTR_LESS_THAN;
}

std::wstring_view RootOf(std::wstring_view path)
{
    return path.substr(0, RootLength(path));
}

bool IsRoot(std::wstring_view path)
{
    return !path.empty() && RootLength(path) == path.size();
}

bool IsServer(std::wstring_view path)
{
    return IsRoot(path) && path.starts_with(L"\\\\") && path.find(L'\\', 2) == std::wstring_view::npos;
}

std::wstring ToExtendedPath(std::wstring_view path)
{
    if (path.starts_with(L"\\\\"))
    {
        return std::wstring{ExtendedUncPrefix}.append(path.substr(2));
    }
    return std::wstring{ExtendedPrefix}.append(path);
}

} // namespace slipway
