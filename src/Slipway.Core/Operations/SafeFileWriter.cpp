#include "Slipway.Core/Operations/SafeFileWriter.h"

#include <algorithm>
#include <format>
#include <vector>

#include <objbase.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

namespace
{

constexpr size_t PieceSize = 4 * 1024 * 1024;

// Where path really leads. Otherwise the link itself would be replaced by a file.
Result<std::wstring> ResolveLinks(const std::wstring& path)
{
    const std::wstring extended = ToExtendedPath(path);
    const DWORD attributes = GetFileAttributesW(extended.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || !WI_IsFlagSet(attributes, FILE_ATTRIBUTE_REPARSE_POINT))
    {
        // Whether the file exists is up to the caller.
        return extended;
    }
    const wil::unique_hfile file{CreateFileW(extended.c_str(), FILE_READ_ATTRIBUTES,
                                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    const DWORD capacity = GetFinalPathNameByHandleW(file.get(), nullptr, 0, FILE_NAME_NORMALIZED);
    if (capacity == 0)
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    std::wstring target(capacity, L'\0');
    const DWORD length = GetFinalPathNameByHandleW(file.get(), target.data(), capacity, FILE_NAME_NORMALIZED);
    if (length == 0 || length >= capacity)
    {
        return FileError::FromWin32(length == 0 ? GetLastError() : ERROR_INSUFFICIENT_BUFFER, path);
    }
    target.resize(length);
    return target;
}

std::wstring NameForTemporaryFile(const std::wstring& target, std::wstring_view ending)
{
    GUID id{};
    THROW_IF_FAILED(CoCreateGuid(&id));
    wchar_t text[39]{};
    THROW_HR_IF(E_UNEXPECTED, StringFromGUID2(id, text, ARRAYSIZE(text)) == 0);
    return std::format(L"{}\\~{}.{}", target.substr(0, target.find_last_of(L'\\')), text, ending);
}

// Whether file really contains bytes.
std::optional<FileError> Compare(HANDLE file, std::string_view bytes, const std::wstring& path)
{
    if (!SetFilePointerEx(file, {}, nullptr, FILE_BEGIN))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    std::vector<char> piece(PieceSize);
    while (true)
    {
        DWORD read = 0;
        if (!ReadFile(file, piece.data(), static_cast<DWORD>(piece.size()), &read, nullptr))
        {
            return FileError::FromWin32(GetLastError(), path);
        }
        if (!bytes.starts_with(std::string_view{piece.data(), read}) || (read == 0 && !bytes.empty()))
        {
            return FileError{FileErrorKind::Damaged, ERROR_FILE_CORRUPT, path};
        }
        if (read == 0)
        {
            return std::nullopt;
        }
        bytes.remove_prefix(read);
    }
}

std::optional<FileError> WriteNewFile(const std::wstring& temporary, std::string_view bytes,
                                      const std::wstring& path)
{
    std::string_view rest = bytes;
    const wil::unique_hfile file{CreateFileW(temporary.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                                             CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    while (!rest.empty())
    {
        DWORD written = 0;
        if (!WriteFile(file.get(), rest.data(), static_cast<DWORD>(std::min(PieceSize, rest.size())),
                       &written, nullptr))
        {
            return FileError::FromWin32(GetLastError(), path);
        }
        rest.remove_prefix(written);
    }
    // Without this, a power failure could leave an empty file in the place of the old one.
    if (!FlushFileBuffers(file.get()))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    return Compare(file.get(), bytes, path);
}

std::optional<FileError> CheckState(const std::wstring& path, const std::optional<FileStamp>& expected)
{
    const Result<FileStamp> current = StampOf(path);
    if (current.HasValue())
    {
        return expected == current.Value()
                   ? std::nullopt
                   : std::optional{FileError{FileErrorKind::AlreadyExists, ERROR_FILE_EXISTS, path}};
    }
    // If the file has disappeared, nothing can be overwritten.
    return current.Error().kind == FileErrorKind::NotFound ? std::nullopt : std::optional{current.Error()};
}

// Puts temporary into the place of target, which exists. Returns what is left of the old file.
Result<std::optional<std::wstring>> Replace(const std::wstring& target, const std::wstring& temporary,
                                            const std::wstring& path)
{
    const std::wstring backup = NameForTemporaryFile(target, L"bak");
    if (!ReplaceFileW(target.c_str(), temporary.c_str(), backup.c_str(), 0, nullptr, nullptr))
    {
        const DWORD error = GetLastError();
        if (error == ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 &&
            !MoveFileExW(backup.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH))
        {
            // The old file still exists under its other name. The user has to learn where.
            return FileError::FromWin32(GetLastError(), backup);
        }
        return FileError::FromWin32(error, path);
    }
    return DeleteFileW(backup.c_str()) ? std::nullopt : std::optional{backup};
}

} // namespace

Result<WrittenFile> WriteFileSafely(const std::wstring& path, std::string_view bytes,
                                    const std::optional<FileStamp>& expected)
{
    const Result<std::wstring> target = ResolveLinks(path);
    if (!target.HasValue())
    {
        return target.Error();
    }
    if (const auto error = CheckState(path, expected))
    {
        return *error;
    }
    const std::wstring temporary = NameForTemporaryFile(target.Value(), L"tmp");
    // Does nothing once the file has taken its place.
    const auto cleanUp = wil::scope_exit([&] { DeleteFileW(temporary.c_str()); });
    if (const auto error = WriteNewFile(temporary, bytes, path))
    {
        return *error;
    }
    // Writing can take a while.
    if (const auto error = CheckState(path, expected))
    {
        return *error;
    }
    std::optional<std::wstring> leftover;
    if (GetFileAttributesW(target.Value().c_str()) != INVALID_FILE_ATTRIBUTES)
    {
        Result<std::optional<std::wstring>> replaced = Replace(target.Value(), temporary, path);
        if (!replaced.HasValue())
        {
            return replaced.Error();
        }
        leftover = std::move(replaced).Value();
    }
    // Fails if there is a file by now.
    else if (!MoveFileExW(temporary.c_str(), target.Value().c_str(), MOVEFILE_WRITE_THROUGH))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    const Result<FileStamp> stamp = StampOf(path);
    if (!stamp.HasValue())
    {
        return stamp.Error();
    }
    return WrittenFile{stamp.Value(), std::move(leftover)};
}

} // namespace slipway
