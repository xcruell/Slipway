#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// A kind of file that a program can open.
struct FileType
{
    // Tells it from the others of the program. Must never change, because Windows remembers it.
    std::wstring id;
    // What the Explorer shows in the column for the type.
    std::wstring name;
    std::filesystem::path icon;
    // Without the dot.
    std::vector<std::wstring> extensions;
};

// Makes Windows offer the program under "Open with" and in its settings for standard programs, for the
// current user only. Which program is the standard one remains the decision of the user, Windows lets no
// program change that. Windows then also shows the icons. Throws if Windows refuses.
class FileTypeRegistration
{
public:
    // program is what Windows starts. Tests use another root.
    FileTypeRegistration(ProgramIdentity identity, std::filesystem::path program,
                         const std::wstring& root = L"Software");

    // Whether Windows starts this copy of the program.
    [[nodiscard]] bool IsOn() const;
    void TurnOn(const std::vector<FileType>& types) const;
    void TurnOff() const;
    // For every start: a new version may know other types, and the registered copy may be gone. Changes
    // nothing while the registration is off or belongs to another copy.
    void Renew(const std::vector<FileType>& types) const;

private:
    [[nodiscard]] std::optional<std::filesystem::path> RegisteredProgram() const;
    [[nodiscard]] std::wstring Command() const;
    // Under which Windows knows the type.
    [[nodiscard]] std::wstring NameOf(const FileType& type) const;
    // The names of the types, by extension with its dot.
    [[nodiscard]] std::map<std::wstring, std::wstring> Associations() const;
    void Write(const FileType& type) const;
    void Remove(const std::map<std::wstring, std::wstring>& associations,
                const std::map<std::wstring, std::wstring>& kept) const;

    ProgramIdentity m_identity;
    std::filesystem::path m_program;
    std::filesystem::path m_classes;
    // Describes the program to Windows.
    std::filesystem::path m_capabilities;
    std::filesystem::path m_ownKey;
    std::filesystem::path m_applications;
    // For programs that the user chose as a file, instead of from the list.
    std::filesystem::path m_application;
};

} // namespace slipway
