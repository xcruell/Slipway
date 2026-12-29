#pragma once

#include <chrono>
#include <functional>
#include <optional>
#include <string>

namespace slipway
{

// Finds the entry of a list that begins with what the user types.
class TypeAhead
{
public:
    using Time = std::chrono::steady_clock::time_point;

    // Later letters begin a new word.
    static constexpr std::chrono::milliseconds Pause{1000};

    // current is the index of the entry with the focus, or -1. The search goes on from there, and begins
    // again at the top. The same letter several times leads through all entries that begin with it.
    [[nodiscard]] std::optional<int> Find(wchar_t letter, Time now, int current, int count,
                                          const std::function<std::wstring(int index)>& nameOf);

    // A space belongs to a name only after its first letter.
    [[nodiscard]] bool IsTyping(Time now) const noexcept;

private:
    std::wstring m_text;
    Time m_last{};
};

} // namespace slipway
