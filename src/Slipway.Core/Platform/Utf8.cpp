#include "Slipway.Core/Platform/Utf8.h"

#include <Windows.h>
#include <wil/result.h>
#include <wil/safecast.h>

namespace slipway
{

std::string ToUtf8(std::wstring_view text)
{
    if (text.empty())
    {
        return {};
    }
    const int sourceLength = wil::safe_cast<int>(text.size());
    const int length =
        WideCharToMultiByte(CP_UTF8, 0, text.data(), sourceLength, nullptr, 0, nullptr, nullptr);
    THROW_LAST_ERROR_IF(length == 0);
    std::string result(static_cast<size_t>(length), '\0');
    THROW_LAST_ERROR_IF(WideCharToMultiByte(CP_UTF8, 0, text.data(), sourceLength, result.data(), length,
                                            nullptr, nullptr) == 0);
    return result;
}

std::optional<std::wstring> FromUtf8(std::string_view bytes)
{
    if (bytes.empty())
    {
        return std::wstring{};
    }
    const int sourceLength = wil::safe_cast<int>(bytes.size());
    const int length =
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), sourceLength, nullptr, 0);
    if (length == 0)
    {
        THROW_LAST_ERROR_IF(GetLastError() != ERROR_NO_UNICODE_TRANSLATION);
        return std::nullopt;
    }
    std::wstring result(static_cast<size_t>(length), L'\0');
    THROW_LAST_ERROR_IF(MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), sourceLength,
                                            result.data(), length) == 0);
    return result;
}

} // namespace slipway
