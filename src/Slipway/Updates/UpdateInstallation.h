#pragma once

#include "Slipway.Core/Operations/FileOperationService.h"
#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway.Core/Platform/ShellThread.h"
#include "Slipway.Core/Updates/StartOptions.h"
#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Updates/UpdateViewModel.h"

namespace slipway
{

struct InstallationServices
{
    ProgramIdentity program;
    // Not the one of files.
    ShellThread& thread;
    FileOperationService& files;
    ErrorReporter& errors;
    // Other programs in the app folder that end together with this one, though not at the same moment.
    std::vector<std::wstring> companions;
    // Before an old version goes away: lets everything that leads into its folder lead to this program instead.
    // Runs on thread. Only for what the program itself has set up in Windows.
    std::function<void(const std::filesystem::path& folder)> replaceOldPaths;
};

// Does what an update wants from this start: replace the older version and start the new one, or remove the
// download afterwards. True if the program must open no window. exit then runs on the UI thread, where this
// has to be called as well. If something fails, the user learns it, and the old version starts again.
// At every other start, it removes what older single programs have left behind.
[[nodiscard]] bool ContinueUpdate(InstallationServices services, const StartOptions& options,
                                  UpdateViewModel& updates, std::function<void()> exit);

} // namespace slipway
