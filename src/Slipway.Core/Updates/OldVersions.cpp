#include "Slipway.Core/Updates/OldVersions.h"

#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Platform/FileVersion.h"
#include "Slipway.Core/Platform/ProgramStart.h"

namespace slipway
{

namespace fs = std::filesystem;

std::vector<fs::path> FindOldVersions(const ProgramIdentity& program, const fs::path& own,
                                      const fs::path& installed, const fs::path& root)
{
    const bool isOneOfThem = IsSamePath(own.parent_path().wstring(), root.wstring());
    if (!fs::exists(root) || (!isOneOfThem && !IsSamePath(own.wstring(), installed.wstring())))
    {
        return {};
    }
    const fs::path file = fs::path{AppFolderName} / ProgramFileName(program);
    const auto current = VersionOf(own / file);
    std::vector<fs::path> old;
    bool isAll = true;
    for (const auto& entry : fs::directory_iterator{root})
    {
        const auto version = VersionOf(entry.path() / file);
        if (version && current && *version <= *current &&
            !IsSamePath(entry.path().wstring(), own.wstring()) && !IsRunningElsewhere(entry.path() / file))
        {
            old.push_back(entry.path());
        }
        else
        {
            isAll = false;
        }
    }
    return isAll ? std::vector{root} : old;
}

} // namespace slipway
