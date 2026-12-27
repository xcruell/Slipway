#include "Slipway.Core/Updates/CheckedFile.h"

#include <utility>

#include <wil/safecast.h>

namespace slipway
{

CheckedFile::CheckedFile(std::filesystem::path path) : m_path{std::move(path)} {}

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
    m_checksum.Add(bytes);
    return std::nullopt;
}

std::optional<FileError> CheckedFile::Finish(const std::wstring& sha256)
{
    m_file.reset();
    return m_checksum.Finish() == sha256 ? std::nullopt
                                         : std::optional{FileError::FromWin32(ERROR_FILE_CORRUPT, m_path)};
}

} // namespace slipway
