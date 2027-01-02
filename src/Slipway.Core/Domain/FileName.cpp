#include "Slipway.Core/Domain/FileName.h"

#include <algorithm>
#include <string>

#include <Windows.h>

namespace slipway
{

namespace
{

constexpr size_t MaximumLength = 255;

bool IsReserved(std::wstring_view name)
{
    // The extension does not matter: "NUL.txt" is reserved as well.
    std::wstring stem{name.substr(0, name.find(L'.'))};
    stem.erase(stem.find_last_not_of(L' ') + 1);
    const auto isStem = [&stem](const std::wstring& reserved) {
        return CompareStringOrdinal(stem.c_str(), -1, reserved.c_str(), -1, TRUE) == CSTR_EQUAL;
    };
    if (std::ranges::any_of(std::initializer_list<std::wstring>{L"CON", L"PRN", L"AUX", L"NUL"}, isStem))
    {
        return true;
    }
    return stem.size() == 4 && stem[3] >= L'1' && stem[3] <= L'9' &&
           (isStem(std::wstring{L"COM"} + stem[3]) || isStem(std::wstring{L"LPT"} + stem[3]));
}

} // namespace

bool IsValidFileName(std::wstring_view name)
{
    if (name.empty() || name.size() > MaximumLength || name.back() == L'.' || name.back() == L' ' ||
        name.front() == L' ')
    {
        return false;
    }
    const auto isForbidden = [](wchar_t character) {
        return character < 32 || std::wstring_view{L"\\/:*?\"<>|"}.find(character) != std::wstring_view::npos;
    };
    return std::ranges::none_of(name, isForbidden) && !IsReserved(name);
}

std::optional<std::vector<std::wstring>> ReadFolderNames(std::wstring_view text)
{
    constexpr std::wstring_view Separators = L"\\/";
    if (!text.empty() && Separators.find(text.back()) != std::wstring_view::npos)
    {
        text.remove_suffix(1);
    }
    std::vector<std::wstring> names;
    for (size_t start = 0; start <= text.size();)
    {
        const size_t end = std::min(text.find_first_of(Separators, start), text.size());
        const std::wstring_view name = text.substr(start, end - start);
        if (!IsValidFileName(name))
        {
            return std::nullopt;
        }
        names.emplace_back(name);
        start = end + 1;
    }
    return names;
}

size_t LengthWithoutExtension(std::wstring_view name, bool isFolder)
{
    const size_t dot = name.rfind(L'.');
    // The name of a file such as ".gitignore" is not an extension.
    return isFolder || dot == std::wstring_view::npos || dot == 0 ? name.size() : dot;
}

bool MatchesSearch(std::wstring_view name, std::wstring_view query)
{
    for (size_t start = query.find_first_not_of(L' '); start != std::wstring_view::npos;)
    {
        const std::wstring_view word = query.substr(start, query.find(L' ', start) - start);
        if (FindStringOrdinal(FIND_FROMSTART, name.data(), static_cast<int>(name.size()), word.data(),
                              static_cast<int>(word.size()), TRUE) < 0)
        {
            return false;
        }
        start = query.find_first_not_of(L' ', start + word.size());
    }
    return true;
}

} // namespace slipway
