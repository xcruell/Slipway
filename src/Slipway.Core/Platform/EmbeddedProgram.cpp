#include "Slipway.Core/Platform/EmbeddedProgram.h"

#include <cstring>
#include <vector>

#include <Windows.h>
#include <compressapi.h>
#include <wil/resource.h>
#include <wil/result.h>
#include <wil/safecast.h>

#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

namespace fs = std::filesystem;

namespace
{

// The numbers are repeated in SingleProgram.ps1.
constexpr WORD DataResource = 1000;
constexpr WORD IdResource = 1001;

// Written last: without it, unpacking was interrupted.
constexpr const wchar_t* CompleteName = L"unpacked.txt";

using unique_decompressor =
    wil::unique_any<DECOMPRESSOR_HANDLE, decltype(&CloseDecompressor), CloseDecompressor>;

// Empty if there is no such resource.
std::span<const uint8_t> FindData(WORD name)
{
    const HRSRC resource = FindResourceW(nullptr, MAKEINTRESOURCEW(name), RT_RCDATA);
    if (!resource)
    {
        return {};
    }
    const HGLOBAL loaded = LoadResource(nullptr, resource);
    THROW_LAST_ERROR_IF_NULL(loaded);
    return {static_cast<const uint8_t*>(LockResource(loaded)), SizeofResource(nullptr, resource)};
}

// Empty if the data is damaged.
std::vector<uint8_t> Expand(std::span<const uint8_t> data)
{
    unique_decompressor decompressor;
    THROW_IF_WIN32_BOOL_FALSE(CreateDecompressor(COMPRESS_ALGORITHM_LZMS, nullptr, &decompressor));
    SIZE_T size = 0;
    // Only asks for the size, which counts as a failure.
    if (Decompress(decompressor.get(), data.data(), data.size(), nullptr, 0, &size) ||
        GetLastError() != ERROR_INSUFFICIENT_BUFFER)
    {
        return {};
    }
    std::vector<uint8_t> result(size);
    if (!Decompress(decompressor.get(), data.data(), data.size(), result.data(), result.size(), &size) ||
        size != result.size())
    {
        return {};
    }
    return result;
}

// Takes a part from the beginning of data. Empty if there is not enough left.
std::optional<std::span<const uint8_t>> Take(std::span<const uint8_t>& data, uint64_t size)
{
    if (size > data.size())
    {
        return std::nullopt;
    }
    const auto part = data.first(static_cast<size_t>(size));
    data = data.subspan(static_cast<size_t>(size));
    return part;
}

struct PackedFile
{
    fs::path path;
    std::span<const uint8_t> content;
};

// Every file is stored as: length of the path in characters (4 bytes), size of the content (8 bytes), path,
// content. Empty if that does not fit.
std::optional<PackedFile> TakeFile(std::span<const uint8_t>& data)
{
    uint32_t length = 0;
    uint64_t size = 0;
    const auto lengthBytes = Take(data, sizeof(length));
    const auto sizeBytes = Take(data, sizeof(size));
    if (!lengthBytes || !sizeBytes)
    {
        return std::nullopt;
    }
    std::memcpy(&length, lengthBytes->data(), sizeof(length));
    std::memcpy(&size, sizeBytes->data(), sizeof(size));
    const auto pathBytes = Take(data, uint64_t{length} * sizeof(wchar_t));
    const auto content = Take(data, size);
    if (!pathBytes || !content)
    {
        return std::nullopt;
    }
    std::wstring path(length, L'\0');
    std::memcpy(path.data(), pathBytes->data(), pathBytes->size());
    return PackedFile{std::move(path), *content};
}

std::optional<FileError> Write(const fs::path& path, std::span<const uint8_t> content)
{
    std::error_code error;
    fs::create_directories(path.parent_path(), error);
    if (error)
    {
        return FileError::FromWin32(static_cast<DWORD>(error.value()), path.parent_path());
    }
    const wil::unique_hfile file{CreateFileW(ToExtendedPath(path.wstring()).c_str(), GENERIC_WRITE, 0,
                                             nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)};
    DWORD written = 0;
    if (!file ||
        !WriteFile(file.get(), content.data(), wil::safe_cast<DWORD>(content.size()), &written, nullptr))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    return std::nullopt;
}

} // namespace

std::optional<EmbeddedProgram> FindEmbeddedProgram()
{
    const auto data = FindData(DataResource);
    const auto id = FindData(IdResource);
    if (data.empty() || id.empty())
    {
        return std::nullopt;
    }
    std::wstring text(id.size() / sizeof(wchar_t), L'\0');
    std::memcpy(text.data(), id.data(), text.size() * sizeof(wchar_t));
    return EmbeddedProgram{std::move(text), data};
}

std::optional<FileError> Unpack(const ProgramIdentity& identity, const EmbeddedProgram& program,
                                const fs::path& folder)
{
    // Two starts at the same time would write the same files.
    const wil::unique_mutex mutex{
        CreateMutexW(nullptr, FALSE, std::format(L"Local\\{}.Unpacking", identity.name).c_str())};
    THROW_LAST_ERROR_IF_NULL(mutex);
    const auto lock = mutex.acquire();

    const fs::path complete = folder / CompleteName;
    std::error_code error;
    if (fs::exists(complete, error) && fs::exists(folder / AppFolderName / ProgramFileName(identity), error))
    {
        return std::nullopt;
    }
    const std::vector<uint8_t> expanded = Expand(program.data);
    std::span<const uint8_t> rest = expanded;
    if (rest.empty())
    {
        return FileError::FromWin32(ERROR_FILE_CORRUPT, folder);
    }
    while (!rest.empty())
    {
        const auto file = TakeFile(rest);
        if (!file)
        {
            return FileError::FromWin32(ERROR_FILE_CORRUPT, folder);
        }
        if (auto failure = Write(folder / file->path, file->content))
        {
            return failure;
        }
    }
    return Write(complete, {});
}

} // namespace slipway
