#pragma once

#include <filesystem>
#include <string>

namespace slipway
{

// What tells one program from another. Must never change, because folders are named after it.
struct ProgramIdentity
{
    const wchar_t* name;
    // On GitHub, for example "xcruell/Skerry". The releases there are the updates.
    const wchar_t* repository;
};

// %LOCALAPPDATA%\<name> of the current user, for everything that belongs to this computer only. May not
// exist yet, like all of these.
[[nodiscard]] std::filesystem::path LocalDataDirectory(const ProgramIdentity& program);

[[nodiscard]] std::filesystem::path LogDirectory(const ProgramIdentity& program);

// For downloaded versions. Exists only during an update.
[[nodiscard]] std::filesystem::path UpdateDirectory(const ProgramIdentity& program);

// %LOCALAPPDATA%\Programs\<name>, the place of Windows for programs of one user. The program in a single file
// unpacks itself there. The path stays the same with every version, so that shortcuts keep working.
[[nodiscard]] std::filesystem::path InstalledProgramDirectory(const ProgramIdentity& program);

// Where it did so before, with a folder for every version.
[[nodiscard]] std::filesystem::path OldVersionsDirectory(const ProgramIdentity& program);

// %APPDATA%\<name>\settings.json of the current user.
[[nodiscard]] std::filesystem::path SettingsFilePath(const ProgramIdentity& program);

// Where the running program lies.
[[nodiscard]] std::filesystem::path ProgramDirectory();

// A finished program folder contains a launcher, and next to it this folder with the program itself.
inline constexpr const wchar_t* AppFolderName = L"app";

// Of the launcher as well as of the program in the app folder, for example "Skerry.exe".
[[nodiscard]] std::wstring ProgramFileName(const ProgramIdentity& program);

// What the user starts: the launcher, or the program itself if there is none.
[[nodiscard]] std::filesystem::path StartedProgram(const ProgramIdentity& program);

} // namespace slipway
