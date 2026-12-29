#pragma once

#include <cstdint>
#include <string>

namespace slipway
{

enum class TimePrecision
{
    Minutes,
    // For files that were created shortly after each other.
    Seconds,
};

// Local date and time in the format of the user, for example "23.12.2026 14:05". time is a FILETIME value in
// UTC. Empty if it is unknown, or so far away that Windows cannot show it.
[[nodiscard]] std::wstring FormatTime(uint64_t time, TimePrecision precision = TimePrecision::Minutes);

} // namespace slipway
