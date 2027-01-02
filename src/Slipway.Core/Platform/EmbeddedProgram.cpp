#include "Slipway.Core/Platform/EmbeddedProgram.h"

#include <chrono>
#include <cstring>
#include <format>
#include <vector>

#include <Windows.h>
#include <compressapi.h>
#include <wil/resource.h>
#include <wil/result.h>
#include <wil/safecast.h>

#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Domain/VersionNumber.h"
#include "Slipway.Core/Platform/FileVersion.h"
#include "Slipway.Core/Platform/ProgramEnd.h"
#include "Slipway.Core/Platform/ProgramStart.h"
#include "Slipway.Core/Platform/StandbyProcess.h"
#include "Slipway.Core/Updates/StartOptions.h"

namespace slipway
{

namespace fs = std::filesystem;

namespace
{

// The numbers are repeated in SingleProgram.ps1.
constexpr WORD DataResource = 1000;
constexpr WORD IdResource = 1001;

// The old version may ask its user something before it closes.
constexpr std::chrono::seconds LongestClosing{30};

// Contains the id of what was unpacked, and nothing before everything is there. Lies in the app folder, which
// an update replaces as a whole.
constexpr const wchar_t* MarkerName = L"unpacked.txt";

fs::path MarkerIn(const fs::path& folder)
{
    return folder / AppFolderName / MarkerName;
}

// Empty if there is none. An empty text means that unpacking was interrupted.
std::optional<std::wstring> ReadMarker(const fs::path& folder)
{
    const wil::unique_hfile file{CreateFileW(MarkerIn(folder).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
    {
        return std::nullopt;
    }
    wchar_t text[128]{};
    DWORD size = 0;
    THROW_IF_WIN32_BOOL_FALSE(ReadFile(file.get(), text, sizeof(text), &size, nullptr));
    return std::wstring{text, size / sizeof(wchar_t)};
}

// Two starts at the same time would write the same files.
wil::unique_mutex CreateStartMutex(const ProgramIdentity& identity)
{
    wil::unique_mutex mutex{
        CreateMutexW(nullptr, FALSE, std::format(L"Local\\{}.Unpacking", identity.name).c_str())};
    THROW_LAST_ERROR_IF_NULL(mutex);
    return mutex;
}

// Whether a start of program should install it over the version in installed.
bool IsReplacedBy(const EmbeddedProgram& program, const fs::path& installed, const fs::path& file)
{
    const auto newVersion = VersionNumber::Parse(program.id.substr(0, program.id.find(L'-')));
    THROW_HR_IF(E_UNEXPECTED, !newVersion);
    const auto oldVersion = VersionOf(file);
    if (oldVersion != newVersion)
    {
        return !oldVersion || *oldVersion < *newVersion;
    }
    // Another build of the same version. After an update from GitHub there is no marker.
    const auto marker = ReadMarker(installed);
    return marker && *marker != program.id;
}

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
    const auto mutex = CreateStartMutex(identity);
    const auto lock = mutex.acquire();

    std::error_code error;
    if (!ReadMarker(folder).value_or(L"").empty() &&
        fs::exists(folder / AppFolderName / ProgramFileName(identity), error))
    {
        return std::nullopt;
    }
    const std::vector<uint8_t> expanded = Expand(program.data);
    std::span<const uint8_t> rest = expanded;
    if (rest.empty())
    {
        return FileError::FromWin32(ERROR_FILE_CORRUPT, folder);
    }
    if (auto failure = Write(MarkerIn(folder), {}))
    {
        return failure;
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
    return Write(MarkerIn(folder),
                 {reinterpret_cast<const uint8_t*>(program.id.data()), program.id.size() * sizeof(wchar_t)});
}

Result<std::optional<ProgramToStart>> PrepareProgram(const ProgramIdentity& identity,
                                                     const EmbeddedProgram& program,
                                                     const fs::path& installed, const fs::path& updates)
{
    using Prepared = std::optional<ProgramToStart>;

    const fs::path file = fs::path{AppFolderName} / ProgramFileName(identity);
    const auto marker = ReadMarker(installed);
    const bool isInterrupted = marker && marker->empty();
    if (isInterrupted || !fs::exists(installed / file))
    {
        if (!marker && fs::exists(installed) && !fs::is_empty(installed))
        {
            return FileError::FromWin32(ERROR_ALREADY_EXISTS, installed);
        }
        if (auto error = Unpack(identity, program, installed))
        {
            return std::move(*error);
        }
        return Prepared{{installed / file, {}}};
    }
    if (!IsReplacedBy(program, installed, installed / file))
    {
        return Prepared{{installed / file, {}}};
    }
    if (IsRunningElsewhere(installed / file))
    {
        return FileError::FromWin32(ERROR_SHARING_VIOLATION, installed);
    }
    const fs::path source = updates / program.id;
    if (IsRunningElsewhere(source / file))
    {
        return Prepared{};
    }
    if (auto error = Unpack(identity, program, source))
    {
        return std::move(*error);
    }
    const StartOptions options{.installation = StartOptions::Installation{
                                   installed / ProgramFileName(identity), GetCurrentProcessId()}};
    return Prepared{{source / file, options.Arguments()}};
}

std::optional<FileError> StartEmbeddedProgram(const ProgramIdentity& identity, const EmbeddedProgram& program,
                                              const std::wstring& arguments,
                                              const std::function<bool()>& mayClose)
{
    const auto mutex = CreateStartMutex(identity);
    const auto lock = mutex.acquire();
    const fs::path installed = InstalledProgramDirectory(identity);
    const fs::path oldProgram = installed / AppFolderName / ProgramFileName(identity);
    const auto prepare = [&] {
        return PrepareProgram(identity, program, installed, UpdateDirectory(identity));
    };
    const auto isBlocked = [&](const auto& result) {
        return !result.HasValue() && result.Error().kind == FileErrorKind::InUse &&
               IsRunningElsewhere(oldProgram);
    };
    auto prepared = prepare();
    if (isBlocked(prepared))
    {
        // Has no window, so the user could not close it.
        StandbyProcess::End(identity);
        prepared = prepare();
    }
    if (isBlocked(prepared))
    {
        if (!mayClose())
        {
            return std::nullopt;
        }
        CloseProgram(identity, oldProgram, LongestClosing);
        prepared = prepare();
    }
    if (!prepared.HasValue())
    {
        return prepared.Error();
    }
    const auto& start = prepared.Value();
    if (!start)
    {
        return std::nullopt;
    }
    // The update knows no other arguments. Files that the user opened with the new version are not passed on
    // then.
    return StartProgram(start->file, start->arguments.empty() ? arguments : start->arguments,
                        StartFolder::Current);
}

} // namespace slipway
