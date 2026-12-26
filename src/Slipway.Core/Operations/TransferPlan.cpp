#include "Slipway.Core/Operations/TransferPlan.h"

#include <algorithm>
#include <format>
#include <optional>
#include <string_view>

#include <Windows.h>
#include <wil/resource.h>

#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

namespace
{

bool IsFolder(const WIN32_FIND_DATAW& data)
{
    return WI_IsFlagSet(data.dwFileAttributes, FILE_ATTRIBUTE_DIRECTORY);
}

// Leads to another place. Folders of cloud programs are marked in a similar way, but are none.
bool IsLink(const WIN32_FIND_DATAW& data)
{
    return WI_IsFlagSet(data.dwFileAttributes, FILE_ATTRIBUTE_REPARSE_POINT) &&
           IsReparseTagNameSurrogate(data.dwReserved0);
}

wil::unique_hfind FindFirst(const std::wstring& pattern, WIN32_FIND_DATAW& data)
{
    return wil::unique_hfind{FindFirstFileExW(ToExtendedPath(pattern).c_str(), FindExInfoBasic, &data,
                                              FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH)};
}

std::optional<WIN32_FIND_DATAW> Look(const std::wstring& path)
{
    WIN32_FIND_DATAW data{};
    const auto search = FindFirst(path, data);
    return search ? std::optional{data} : std::nullopt;
}

Result<std::vector<WIN32_FIND_DATAW>> List(const std::wstring& folder)
{
    std::vector<WIN32_FIND_DATAW> entries;
    WIN32_FIND_DATAW data{};
    const auto search = FindFirst(JoinPath(folder, L"*"), data);
    if (!search)
    {
        const DWORD error = GetLastError();
        // The root of an empty drive does not even contain ".".
        return error == ERROR_FILE_NOT_FOUND
                   ? Result{std::move(entries)}
                   : Result<std::vector<WIN32_FIND_DATAW>>{FileError::FromWin32(error, folder)};
    }
    do
    {
        if (const std::wstring_view name{data.cFileName}; name != L"." && name != L"..")
        {
            entries.push_back(data);
        }
    } while (FindNextFileW(search.get(), &data));
    if (const DWORD error = GetLastError(); error != ERROR_NO_MORE_FILES)
    {
        return FileError::FromWin32(error, folder);
    }
    return entries;
}

NameClash::Entry Describe(const std::wstring& path, const WIN32_FIND_DATAW& data)
{
    const ULARGE_INTEGER size{.u = {data.nFileSizeLow, data.nFileSizeHigh}};
    const ULARGE_INTEGER modified{
        .u = {data.ftLastWriteTime.dwLowDateTime, data.ftLastWriteTime.dwHighDateTime}};
    return {path, IsFolder(data), size.QuadPart, modified.QuadPart};
}

// Adds an entry that exists. Returns an error if a folder inside cannot be read.
std::optional<FileError> Add(TransferPlan& plan, const std::wstring& source, const WIN32_FIND_DATAW& incoming,
                             const std::wstring& folder, bool isGiven)
{
    const std::wstring target = JoinPath(folder, NameIn(source));
    const auto existing = Look(target);
    if (!existing)
    {
        plan.items.push_back({source, folder, {}});
        return std::nullopt;
    }
    const bool canMerge =
        IsFolder(incoming) && IsFolder(*existing) && !IsLink(incoming) && !IsLink(*existing);
    if (!canMerge)
    {
        plan.clashes.push_back({Describe(source, incoming), Describe(target, *existing),
                                !IsFolder(incoming) && !IsFolder(*existing)});
        return std::nullopt;
    }
    const auto content = List(source);
    if (!content.HasValue())
    {
        return content.Error();
    }
    if (isGiven)
    {
        plan.merged.push_back({source, folder, {}});
    }
    for (const WIN32_FIND_DATAW& entry : content.Value())
    {
        if (auto error = Add(plan, JoinPath(source, entry.cFileName), entry, target, false))
        {
            return error;
        }
    }
    return std::nullopt;
}

} // namespace

Result<TransferPlan> PlanTransfer(const std::vector<std::wstring>& paths, const std::wstring& folder)
{
    TransferPlan plan;
    for (const std::wstring& path : paths)
    {
        // Drives and shares are not entries of a folder.
        const auto entry = IsRoot(path) ? std::nullopt : Look(path);
        if (!entry)
        {
            // Windows reports it if there is really nothing.
            plan.items.push_back({path, folder, {}});
            continue;
        }
        if (auto error = Add(plan, path, *entry, folder, true))
        {
            return *std::move(error);
        }
    }
    return plan;
}

std::wstring FindFreeName(const std::wstring& folder, const std::wstring& name, bool isFolder,
                          const std::set<std::wstring, PathLess>& taken)
{
    const size_t dot = isFolder ? std::wstring::npos : name.rfind(L'.');
    // A name such as ".gitignore" has no extension.
    const size_t length = dot == std::wstring::npos || dot == 0 ? name.size() : dot;
    const std::wstring_view stem = std::wstring_view{name}.substr(0, length);
    const std::wstring_view extension = std::wstring_view{name}.substr(length);
    for (int number = 2;; ++number)
    {
        std::wstring free = std::format(L"{} ({}){}", stem, number, extension);
        if (const std::wstring path = JoinPath(folder, free); !taken.contains(path) && !PathExists(path))
        {
            return free;
        }
    }
}

std::wstring JoinPath(const std::wstring& folder, std::wstring_view name)
{
    return folder.ends_with(L'\\') ? std::format(L"{}{}", folder, name)
                                   : std::format(L"{}\\{}", folder, name);
}

bool PathExists(const std::wstring& path)
{
    return GetFileAttributesW(ToExtendedPath(path).c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool ContainsNoFiles(const std::wstring& folder)
{
    const auto content = List(folder);
    return content.HasValue() && std::ranges::all_of(content.Value(), [&](const WIN32_FIND_DATAW& entry) {
               return IsFolder(entry) && !IsLink(entry) && ContainsNoFiles(JoinPath(folder, entry.cFileName));
           });
}

} // namespace slipway
