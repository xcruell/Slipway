#include "Slipway.Core/Domain/FileTime.h"

#include <format>

#include <Windows.h>
#include <wil/result.h>

namespace slipway
{

std::wstring FormatTime(uint64_t time, TimePrecision precision)
{
    const ULARGE_INTEGER ticks{.QuadPart = time};
    const FILETIME fileTime{ticks.LowPart, ticks.HighPart};
    SYSTEMTIME utc{};
    SYSTEMTIME local{};
    // Damaged drives and archives contain times that do not exist.
    if (time == 0 || !FileTimeToSystemTime(&fileTime, &utc) ||
        !SystemTimeToTzSpecificLocalTimeEx(nullptr, &utc, &local))
    {
        return {};
    }

    wchar_t date[80]{};
    THROW_LAST_ERROR_IF(GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, &local, nullptr, date,
                                        ARRAYSIZE(date), nullptr) == 0);
    const DWORD flags = precision == TimePrecision::Minutes ? TIME_NOSECONDS : 0;
    wchar_t clock[80]{};
    THROW_LAST_ERROR_IF(
        GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, flags, &local, nullptr, clock, ARRAYSIZE(clock)) == 0);
    return std::format(L"{} {}", date, clock);
}

} // namespace slipway
