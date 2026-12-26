#include "Slipway.Core/Domain/TextSearch.h"

#include <algorithm>
#include <cwctype>

#include <Windows.h>

namespace slipway
{

namespace
{

// The position of part in text, or -1.
int Find(std::wstring_view text, std::wstring_view part)
{
    return FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
                           FIND_FROMSTART | LINGUISTIC_IGNORECASE | LINGUISTIC_IGNOREDIACRITIC, text.data(),
                           static_cast<int>(text.size()), part.data(), static_cast<int>(part.size()), nullptr,
                           nullptr, nullptr, 0);
}

} // namespace

std::optional<int> RankMatch(std::wstring_view query, std::wstring_view text)
{
    enum Rank
    {
        Start,
        StartOfWord,
        InsideOfWord,
    };
    int rank = Start;
    constexpr std::wstring_view Space = L" ";
    while (true)
    {
        const size_t start = query.find_first_not_of(Space);
        if (start == std::wstring_view::npos)
        {
            return rank;
        }
        query.remove_prefix(start);
        const std::wstring_view word = query.substr(0, query.find_first_of(Space));
        query.remove_prefix(word.size());
        const int position = text.empty() ? -1 : Find(text, word);
        if (position < 0)
        {
            return std::nullopt;
        }
        const bool isStartOfWord = position == 0 || !std::iswalnum(text[static_cast<size_t>(position) - 1]);
        rank = std::max<int>(rank, position == 0 ? Start : isStartOfWord ? StartOfWord : InsideOfWord);
    }
}

} // namespace slipway
