#pragma once

#include <cstddef>
#include <format>
#include <string>
#include <string_view>

namespace slipway
{

// A text for the user with gaps {0}, {1} ... for Count values. A translation may use them in any order, but
// one that lacks a gap or has too many does not compile.
template <size_t Count = 0> class Phrase
{
public:
    // Not explicit, so that the language files stay easy to read.
    consteval Phrase(const wchar_t* text) : m_text{text}
    {
        const std::wstring_view view{text};
        size_t gaps = 0;
        for (size_t index = 0; index < Count; ++index)
        {
            const wchar_t gap[]{L'{', static_cast<wchar_t>(L'0' + index), L'}', L'\0'};
            if (view.empty() || view.find(gap) == std::wstring_view::npos)
            {
                throw "A gap is missing";
            }
        }
        for (const wchar_t character : view)
        {
            gaps += character == L'{' ? 1 : 0;
        }
        if (view.empty() || gaps != Count)
        {
            throw "The text is empty or has unexpected gaps";
        }
    }

    [[nodiscard]] const wchar_t* operator()() const noexcept
        requires(Count == 0)
    {
        return m_text;
    }

    template <typename... Values>
    [[nodiscard]] std::wstring operator()(const Values&... values) const
        requires(Count > 0 && sizeof...(Values) == Count)
    {
        return std::vformat(m_text, std::make_wformat_args(values...));
    }

private:
    const wchar_t* m_text;
};

} // namespace slipway
