#include "Slipway.Core/Platform/HttpsRequest.h"

#include <algorithm>
#include <array>

#include <Windows.h>
#include <winhttp.h>
#include <wil/resource.h>
#include <wil/result.h>

namespace slipway
{

namespace
{

constexpr DWORD Success = 200;
// Closing the program waits for a running request at most this long.
constexpr int TimeoutMilliseconds = 10'000;

} // namespace

Result<unsigned long> HttpsGet(const ProgramIdentity& program, const std::wstring& url, std::stop_token stop,
                               const std::function<void(std::span<const char> bytes)>& receive)
{
    const auto lastError = [&url] { return FileError::FromWin32(GetLastError(), url); };

    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS)
    {
        return FileError::FromWin32(ERROR_WINHTTP_INVALID_SERVER_RESPONSE, url);
    }
    const std::wstring host{parts.lpszHostName, parts.dwHostNameLength};
    const std::wstring path{parts.lpszUrlPath, parts.dwUrlPathLength + parts.dwExtraInfoLength};

    // GitHub refuses requests without a program name.
    const wil::unique_winhttp_hinternet session{WinHttpOpen(program.name, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                                            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS,
                                                            0)};
    THROW_LAST_ERROR_IF(!session);
    THROW_IF_WIN32_BOOL_FALSE(WinHttpSetTimeouts(session.get(), TimeoutMilliseconds, TimeoutMilliseconds,
                                                 TimeoutMilliseconds, TimeoutMilliseconds));
    const wil::unique_winhttp_hinternet connection{
        WinHttpConnect(session.get(), host.c_str(), parts.nPort, 0)};
    THROW_LAST_ERROR_IF(!connection);
    // Follows redirects, but by default never from HTTPS to HTTP.
    const wil::unique_winhttp_hinternet request{
        WinHttpOpenRequest(connection.get(), L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                           WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)};
    THROW_LAST_ERROR_IF(!request);
    if (!WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0,
                            0) ||
        !WinHttpReceiveResponse(request.get(), nullptr))
    {
        return lastError();
    }

    DWORD status = 0;
    DWORD size = sizeof(status);
    THROW_IF_WIN32_BOOL_FALSE(
        WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX));
    if (status != Success)
    {
        return status;
    }
    std::array<char, 32 * 1024> buffer;
    while (true)
    {
        if (stop.stop_requested())
        {
            return FileError::FromWin32(ERROR_CANCELLED, url);
        }
        DWORD read = 0;
        if (!WinHttpReadData(request.get(), buffer.data(), static_cast<DWORD>(buffer.size()), &read))
        {
            return lastError();
        }
        if (read == 0)
        {
            return status;
        }
        receive({buffer.data(), read});
    }
}

Result<Download> HttpsRead(const ProgramIdentity& program, const std::wstring& url, size_t mostBytes,
                           std::stop_token stop)
{
    Download download;
    std::stop_source enough;
    const std::stop_callback forward{stop, [&enough] { enough.request_stop(); }};
    const auto status = HttpsGet(program, url, enough.get_token(), [&](std::span<const char> bytes) {
        const size_t count = std::min(bytes.size(), mostBytes - download.bytes.size());
        download.bytes.insert(download.bytes.end(), bytes.begin(), bytes.begin() + count);
        if (download.bytes.size() == mostBytes)
        {
            enough.request_stop();
        }
    });
    if (!status.HasValue())
    {
        const bool isCutOff = !stop.stop_requested() && download.bytes.size() == mostBytes;
        return isCutOff ? Result{std::move(download)} : status.Error();
    }
    if (status.Value() != Success)
    {
        return FileError::FromWin32(ERROR_WINHTTP_INVALID_SERVER_RESPONSE, url);
    }
    download.isComplete = true;
    return download;
}

} // namespace slipway
