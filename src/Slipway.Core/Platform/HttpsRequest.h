#pragma once

#include <functional>
#include <span>
#include <stop_token>
#include <string>
#include <vector>

#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// Fetches an address and returns the HTTP status. receive gets the content piece by piece, but only for
// status 200. Blocks, so never call it on the UI thread. Refuses everything but HTTPS, also in redirects.
// The only place that uses the internet.
[[nodiscard]] Result<unsigned long> HttpsGet(const ProgramIdentity& program, const std::wstring& url,
                                             std::stop_token stop,
                                             const std::function<void(std::span<const char> bytes)>& receive);

struct Download
{
    std::vector<char> bytes;
    // False if there was more than allowed.
    bool isComplete{};
};

// The same for something small, as a whole. Stops after mostBytes. Any status but 200 is an error.
[[nodiscard]] Result<Download> HttpsRead(const ProgramIdentity& program, const std::wstring& url,
                                         size_t mostBytes, std::stop_token stop);

} // namespace slipway
