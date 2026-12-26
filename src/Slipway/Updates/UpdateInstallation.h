#pragma once

#include "Slipway.Core/Operations/FileOperationService.h"
#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway.Core/Platform/ShellThread.h"
#include "Slipway.Core/Updates/StartOptions.h"
#include "Slipway/Composition/ErrorReporter.h"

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
};

// Replaces the program in options.installation with this one, starts it and calls finished on a background
// thread. This program shows no window of its own in the meantime. If something fails, the user learns it,
// and the old version starts again.
void InstallThisVersion(InstallationServices services, StartOptions options, std::function<void()> finished);

} // namespace slipway
