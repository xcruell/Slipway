#include "Slipway.Core/Platform/Sha256.h"

#include <array>
#include <format>

#include <wil/result.h>
#include <wil/safecast.h>

namespace slipway
{

Sha256::Sha256()
{
    THROW_IF_NTSTATUS_FAILED(BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &m_hash, nullptr, 0, nullptr, 0, 0));
}

void Sha256::Add(std::span<const char> bytes)
{
    // The function only reads, although its parameter is not const.
    THROW_IF_NTSTATUS_FAILED(BCryptHashData(m_hash.get(),
                                            reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())),
                                            wil::safe_cast<ULONG>(bytes.size()), 0));
}

std::wstring Sha256::Finish()
{
    std::array<UCHAR, 32> hash{};
    THROW_IF_NTSTATUS_FAILED(BCryptFinishHash(m_hash.get(), hash.data(), static_cast<ULONG>(hash.size()), 0));
    std::wstring digits;
    for (const UCHAR byte : hash)
    {
        digits += std::format(L"{:02x}", byte);
    }
    return digits;
}

} // namespace slipway
