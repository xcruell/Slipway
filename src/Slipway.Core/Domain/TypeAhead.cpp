#include "Slipway.Core/Domain/TypeAhead.h"

#include <Windows.h>

#include <algorithm>

namespace slipway
{

namespace
{

bool StartsWith(const std::wstring& name, const std::wstring& text)
{
    return !name.empty() &&
           FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
                           FIND_STARTSWITH | LINGUISTIC_IGNORECASE | LINGUISTIC_IGNOREDIACRITIC, name.c_str(),
                           static_cast<int>(name.size()), text.c_str(), static_cast<int>(text.size()),
                           nullptr, nullptr, nullptr, 0) == 0;
}

} // namespace

bool TypeAhead::IsTyping(Time now) const noexcept
{
    return !m_text.empty() && now - m_last <= Pause;
}

std::optional<int> TypeAhead::Find(wchar_t letter, Time now, int current, int count,
                                   const std::function<std::wstring(int)>& nameOf)
{
    if (!IsTyping(now))
    {
        m_text.clear();
    }
    m_last = now;
    m_text += letter;
    const bool isRepeated = std::ranges::all_of(m_text, [&](wchar_t other) { return other == letter; });
    const std::wstring text = isRepeated ? std::wstring(1, letter) : m_text;
    // While the user goes on typing, the current entry may still be the right one.
    const int start = isRepeated ? current + 1 : std::max(current, 0);
    for (int step = 0; step < count; ++step)
    {
        const int index = (start + step) % count;
        if (StartsWith(nameOf(index), text))
        {
            return index;
        }
    }
    return std::nullopt;
}

} // namespace slipway
