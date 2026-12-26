#include "Slipway.Core/Settings/SettingsFile.h"

#include <format>
#include <map>
#include <utility>

#include <Windows.h>
#include <roapi.h>
#include <wrl/wrappers/corewrappers.h>
#include <wil/filesystem.h>
#include <wil/result.h>
#include <wil/safecast.h>
#include <wil/winrt.h>

namespace slipway
{

namespace
{

using namespace ABI::Windows::Data::Json;

// The whole content of the file. Null if the file does not exist.
Result<JsonObject> ReadObject(const std::filesystem::path& path)
{
    const wil::unique_hfile file{CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
    {
        const DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
        {
            return JsonObject{};
        }
        return FileError::FromWin32(error, path);
    }
    LARGE_INTEGER size{};
    THROW_IF_WIN32_BOOL_FALSE(GetFileSizeEx(file.get(), &size));
    std::string bytes(wil::safe_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    if (!ReadFile(file.get(), bytes.data(), wil::safe_cast<DWORD>(bytes.size()), &read, nullptr))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    bytes.resize(read);

    if (auto object = ParseJsonObject(bytes))
    {
        return object;
    }
    return FileError::FromWin32(ERROR_FILE_CORRUPT, path);
}

std::wstring ToText(IJsonValue* value)
{
    wil::unique_hstring text;
    THROW_IF_FAILED(value->Stringify(&text));
    return WindowsGetStringRawBuffer(text.get(), nullptr);
}

std::map<std::wstring, wil::com_ptr<IJsonValue>> ListEntries(IJsonObject* object)
{
    using ABI::Windows::Foundation::Collections::IIterable;
    using ABI::Windows::Foundation::Collections::IIterator;
    using ABI::Windows::Foundation::Collections::IKeyValuePair;

    wil::com_ptr<IIterable<IKeyValuePair<HSTRING, IJsonValue*>*>> entries;
    THROW_IF_FAILED(object->QueryInterface(IID_PPV_ARGS(&entries)));
    wil::com_ptr<IIterator<IKeyValuePair<HSTRING, IJsonValue*>*>> position;
    THROW_IF_FAILED(entries->First(&position));
    std::map<std::wstring, wil::com_ptr<IJsonValue>> result;
    boolean hasMore = false;
    THROW_IF_FAILED(position->get_HasCurrent(&hasMore));
    while (hasMore)
    {
        wil::com_ptr<IKeyValuePair<HSTRING, IJsonValue*>> entry;
        THROW_IF_FAILED(position->get_Current(&entry));
        wil::unique_hstring name;
        THROW_IF_FAILED(entry->get_Key(&name));
        THROW_IF_FAILED(entry->get_Value(&result[WindowsGetStringRawBuffer(name.get(), nullptr)]));
        THROW_IF_FAILED(position->MoveNext(&hasMore));
    }
    return result;
}

// Brings what has changed from before to after into object. Without before, everything counts as changed.
void ApplyChanges(IJsonObject* object, IJsonObject* before, IJsonObject* after,
                  const std::vector<const wchar_t*>& optionalNames)
{
    const auto oldEntries = before ? ListEntries(before) : std::map<std::wstring, wil::com_ptr<IJsonValue>>{};
    const auto newEntries = ListEntries(after);
    for (const auto& [name, value] : newEntries)
    {
        const auto old = oldEntries.find(name);
        if (old == oldEntries.end() || ToText(old->second.get()) != ToText(value.get()))
        {
            WriteEntry(object, name.c_str(), value.get());
        }
    }
    for (const auto& [name, value] : oldEntries)
    {
        if (!newEntries.contains(name))
        {
            RemoveEntry(object, name.c_str());
        }
    }
    for (const wchar_t* name : optionalNames)
    {
        if (!before && !newEntries.contains(name))
        {
            RemoveEntry(object, name);
        }
    }
}

// Without this, one window could read the file while another one writes it.
wil::mutex_release_scope_exit LockFile(wil::unique_mutex& mutex, const std::wstring& name)
{
    mutex.create(name.c_str());
    return mutex.acquire();
}

} // namespace

SettingsFile::SettingsFile(std::filesystem::path file, const ProgramIdentity& program)
    : m_file{std::move(file)}, m_mutexName{std::format(L"Local\\{}.Settings", program.name)}
{
}

Result<JsonObject> SettingsFile::Load() const
{
    wil::unique_mutex mutex;
    const auto lock = LockFile(mutex, m_mutexName);
    return ReadObject(m_file);
}

std::optional<FileError> SettingsFile::Save(const JsonObject& current, const JsonObject& previous,
                                            const std::vector<const wchar_t*>& optionalNames) const
{
    wil::unique_mutex mutex;
    const auto lock = LockFile(mutex, m_mutexName);
    const Result<JsonObject> existing = ReadObject(m_file);
    if (!existing.HasValue() && existing.Error().code != ERROR_FILE_CORRUPT)
    {
        return existing.Error();
    }
    JsonObject object;
    if (existing.HasValue())
    {
        object = existing.Value();
    }
    // Nothing can be kept from a damaged file. Load has already reported it.
    if (!object)
    {
        object = CreateJsonObject();
    }
    // In a damaged file, nothing of the previous settings is left.
    ApplyChanges(object.get(), existing.HasValue() ? previous.get() : nullptr, current.get(), optionalNames);
    const std::string bytes = ToJson(object.get());

    if (const HRESULT result = wil::CreateDirectoryDeepNoThrow(m_file.parent_path().c_str()); FAILED(result))
    {
        return FileError::FromHresult(result, m_file);
    }
    const wil::unique_hfile file{
        CreateFileW(m_file.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
    {
        return FileError::FromWin32(GetLastError(), m_file);
    }
    DWORD written = 0;
    // The old content is overwritten and not deleted first, so that the file is never empty in between.
    if (!WriteFile(file.get(), bytes.data(), wil::safe_cast<DWORD>(bytes.size()), &written, nullptr) ||
        !SetEndOfFile(file.get()))
    {
        return FileError::FromWin32(GetLastError(), m_file);
    }
    return std::nullopt;
}

} // namespace slipway
