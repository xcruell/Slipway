#include "Slipway.Core/Platform/FileTypeRegistration.h"

#include <algorithm>
#include <format>

#include <Windows.h>
#include <ShlObj.h>
#include <wil/registry.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Platform/EmptyRegistryKeys.h"

namespace slipway
{

namespace
{

namespace fs = std::filesystem;

constexpr const wchar_t* CommandKey = L"shell\\open\\command";
constexpr const wchar_t* ProgramValue = L"Program";
// Everything that was written, to notice when there is something new.
constexpr const wchar_t* StateValue = L"State";

void SetText(const fs::path& key, const wchar_t* name, const std::wstring& text)
{
    wil::reg::set_value_string(HKEY_CURRENT_USER, key.c_str(), name, text.c_str());
}

std::wstring GetText(const fs::path& key, const wchar_t* name)
{
    return wil::reg::try_get_value_string(HKEY_CURRENT_USER, key.c_str(), name).value_or(std::wstring{});
}

void ThrowUnlessMissing(LSTATUS status)
{
    if (status != ERROR_FILE_NOT_FOUND && status != ERROR_PATH_NOT_FOUND)
    {
        THROW_IF_WIN32_ERROR(status);
    }
}

void RemoveKey(const fs::path& key)
{
    ThrowUnlessMissing(RegDeleteTreeW(HKEY_CURRENT_USER, key.c_str()));
}

// Other programs may have something in the same key.
void RemoveValue(const fs::path& key, const std::wstring& name)
{
    ThrowUnlessMissing(RegDeleteKeyValueW(HKEY_CURRENT_USER, key.c_str(), name.c_str()));
}

std::wstring DescribeState(const fs::path& program, const std::vector<FileType>& types)
{
    std::wstring state = program.wstring();
    for (const FileType& type : types)
    {
        state += std::format(L"|{}:{}:{}:", type.id, type.name, type.icon.wstring());
        for (const std::wstring& extension : type.extensions)
        {
            state += extension + L" ";
        }
    }
    return state;
}

} // namespace

FileTypeRegistration::FileTypeRegistration(ProgramIdentity identity, fs::path program,
                                           const std::wstring& root)
    : m_identity{identity}, m_program{std::move(program)}, m_classes{fs::path{root} / L"Classes"},
      m_capabilities{fs::path{root} / identity.name / L"Capabilities"},
      m_ownKey{fs::path{root} / identity.name}, m_applications{fs::path{root} / L"RegisteredApplications"},
      m_application{m_classes / L"Applications" / ProgramFileName(identity)}
{
}

bool FileTypeRegistration::IsOn() const
{
    const auto program = RegisteredProgram();
    return program && IsSamePath(program->wstring(), m_program.wstring());
}

void FileTypeRegistration::TurnOn(const std::vector<FileType>& types) const
{
    const auto before = Associations();
    std::map<std::wstring, std::wstring> now;
    for (const FileType& type : types)
    {
        Write(type);
        for (const std::wstring& extension : type.extensions)
        {
            now.insert_or_assign(L"." + extension, NameOf(type));
        }
    }
    SetText(m_application, L"FriendlyAppName", m_identity.name);
    SetText(m_application / CommandKey, nullptr, Command());
    SetText(m_capabilities, L"ApplicationName", m_identity.name);
    SetText(m_capabilities, L"ApplicationDescription", m_identity.name);
    SetText(m_capabilities, L"ApplicationIcon", std::format(L"{},0", m_program.wstring()));
    SetText(m_applications, m_identity.name, m_capabilities.wstring());
    // Removing them first would look to Windows as if the standard program had been uninstalled.
    Remove(before, now);
    SetText(m_capabilities, ProgramValue, m_program.wstring());
    SetText(m_capabilities, StateValue, DescribeState(m_program, types));
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
}

void FileTypeRegistration::TurnOff() const
{
    Remove(Associations(), {});
    RemoveValue(m_applications, m_identity.name);
    RemoveKey(m_application);
    RemoveKey(m_capabilities);
    // The program may keep something else there.
    THROW_IF_WIN32_ERROR(RemoveEmptyKeys(m_ownKey, m_ownKey));
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
}

void FileTypeRegistration::Renew(const std::vector<FileType>& types) const
{
    const auto program = RegisteredProgram();
    std::error_code error;
    if (!program || (!IsOn() && fs::exists(*program, error)))
    {
        return;
    }
    if (GetText(m_capabilities, StateValue) != DescribeState(m_program, types))
    {
        TurnOn(types);
    }
}

std::optional<fs::path> FileTypeRegistration::RegisteredProgram() const
{
    const std::wstring program = GetText(m_capabilities, ProgramValue);
    return program.empty() ? std::nullopt : std::optional<fs::path>{program};
}

std::wstring FileTypeRegistration::Command() const
{
    return std::format(L"\"{}\" \"%1\"", m_program.wstring());
}

std::map<std::wstring, std::wstring> FileTypeRegistration::Associations() const
{
    std::map<std::wstring, std::wstring> associations;
    wil::unique_hkey key;
    const LSTATUS status =
        RegOpenKeyExW(HKEY_CURRENT_USER, (m_capabilities / L"FileAssociations").c_str(), 0, KEY_READ, &key);
    ThrowUnlessMissing(status);
    if (status != ERROR_SUCCESS)
    {
        return associations;
    }
    for (const auto& value : wil::make_range(wil::reg::value_iterator{key.get()}, wil::reg::value_iterator{}))
    {
        associations.emplace(value.name, GetText(m_capabilities / L"FileAssociations", value.name.c_str()));
    }
    return associations;
}

std::wstring FileTypeRegistration::NameOf(const FileType& type) const
{
    return std::format(L"{}.{}", m_identity.name, type.id);
}

void FileTypeRegistration::Write(const FileType& type) const
{
    const std::wstring name = NameOf(type);
    const fs::path key = m_classes / name;
    SetText(key, nullptr, type.name);
    SetText(key / L"DefaultIcon", nullptr, type.icon.wstring());
    SetText(key / CommandKey, nullptr, Command());
    for (const std::wstring& extension : type.extensions)
    {
        const std::wstring dotted = L"." + extension;
        SetText(m_classes / dotted / L"OpenWithProgids", name.c_str(), {});
        SetText(m_application / L"SupportedTypes", dotted.c_str(), {});
        SetText(m_capabilities / L"FileAssociations", dotted.c_str(), name);
    }
}

void FileTypeRegistration::Remove(const std::map<std::wstring, std::wstring>& associations,
                                  const std::map<std::wstring, std::wstring>& kept) const
{
    for (const auto& [extension, name] : associations)
    {
        const auto found = kept.find(extension);
        if (found != kept.end() && found->second == name)
        {
            continue;
        }
        const fs::path key = m_classes / extension;
        RemoveValue(key / L"OpenWithProgids", name);
        THROW_IF_WIN32_ERROR(RemoveEmptyKeys(key / L"OpenWithProgids", key));
        if (found == kept.end())
        {
            RemoveValue(m_application / L"SupportedTypes", extension);
            RemoveValue(m_capabilities / L"FileAssociations", extension);
        }
        if (std::ranges::none_of(kept, [&name](const auto& entry) { return entry.second == name; }))
        {
            RemoveKey(m_classes / name);
        }
    }
}

} // namespace slipway
