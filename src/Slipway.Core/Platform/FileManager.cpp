#include "Slipway.Core/Platform/FileManager.h"

#include <filesystem>

#include <Windows.h>
#include <wil/stl.h>
#include <wil/win32_helpers.h>

#include "Slipway.Core/Platform/ProgramRegistration.h"
#include "Slipway.Core/Platform/ProgramStart.h"

namespace slipway
{

namespace
{

std::filesystem::path WindowsExplorer()
{
    return std::filesystem::path{wil::GetWindowsDirectoryW<std::wstring>()} / L"explorer.exe";
}

// Paths cannot contain quotation marks. Only drives end with a backslash, and a single one would swallow the
// closing quotation mark.
std::wstring Quote(const std::wstring& path)
{
    return L"\"" + path + (path.ends_with(L'\\') ? L"\\\"" : L"\"");
}

} // namespace

FileManager::FileManager(const ProgramIdentity& program) noexcept : m_program{program} {}

std::wstring FileManager::Name() const
{
    return FindInstalled(m_program) ? m_program.name : L"Windows Explorer";
}

std::optional<FileError> FileManager::OpenFolder(const std::wstring& folder) const
{
    const auto installed = FindInstalled(m_program);
    return installed ? StartProgram(*installed, L"--folder " + Quote(folder))
                     : StartProgram(WindowsExplorer(), Quote(folder));
}

std::optional<FileError> FileManager::ShowFile(const std::wstring& file) const
{
    const auto installed = FindInstalled(m_program);
    return installed ? StartProgram(*installed, L"--show " + Quote(file))
                     : StartProgram(WindowsExplorer(), L"/select," + Quote(file));
}

} // namespace slipway
