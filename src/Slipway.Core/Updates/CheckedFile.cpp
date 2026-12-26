#include "Slipway.Core/Updates/CheckedFile.h"

#include <array>
#include <format>
#include <utility>

#include <wil/result.h>
#include <wil/safecast.h>

namespace slipway
{

CheckedFile::CheckedFile(std::filesystem::path path) : m_path{std::move(path)}
{
    THROW_IF_NTSTATUS_FAILED(BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &m_hash, nullptr, 0, nullptr, 0, 0));
}

std::optional<FileError> CheckedFile::Create()
{
    m_file.reset(
        CreateFileW(m_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    return m_file ? std::nullopt : std::optional{FileError::FromWin32(GetLastError(), m_path)};
}

std::optional<FileError> CheckedFile::Write(std::span<const char> bytes)
{
    const auto size = wil::safe_cast<DWORD>(bytes.size());
    DWORD written = 0;
    if (!WriteFile(m_file.get(), bytes.data(), size, &written, nullptr))
    {
        return FileError::FromWin32(GetLastError(), m_path);
    }
    // The function only reads, although its parameter is not const.
    THROW_IF_NTSTATUS_FAILED(
        BCryptHashData(m_hash.get(), reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())), size, 0));
    return std::nullopt;
}

std::optional<FileError> CheckedFile::Finish(const std::wstring& sha256)
{
    m_file.reset();
    std::array<UCHAR, 32> hash{};
    THROW_IF_NTSTATUS_FAILED(BCryptFinishHash(m_hash.get(), hash.data(), static_cast<ULONG>(hash.size()), 0));
    std::wstring digits;
    for (const UCHAR byte : hash)
    {
        digits += std::format(L"{:02x}", byte);
    }
    return digits == sha256 ? std::nullopt : std::optional{FileError::FromWin32(ERROR_FILE_CORRUPT, m_path)};
}

} // namespace slipway
