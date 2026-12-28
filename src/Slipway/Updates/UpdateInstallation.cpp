#include "pch.h"
#include "Slipway/Updates/UpdateInstallation.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway.Core/Platform/ProgramStart.h"
#include "Slipway.Core/Updates/UpdateInstaller.h"

namespace slipway
{

namespace
{

constexpr const wchar_t* ErrorContext = L"Install update";
constexpr std::chrono::seconds LongestCompanionEnd{10};

std::wstring Describe(const InstallationFailure& failure)
{
    const Texts& texts = CurrentTexts();
    const auto explain = [&](std::wstring_view state) {
        return std::format(L"{}\n\n{}", failure.error.Message(), state);
    };
    switch (failure.remaining)
    {
    case InstallationFailure::Remaining::OldVersion:
        return explain(texts.oldVersionKept());
    case InstallationFailure::Remaining::NewVersion:
        return explain(texts.oldFilesRemain(failure.backup.wstring()));
    case InstallationFailure::Remaining::Incomplete:
        return explain(texts.oldFilesNotPutBack(failure.backup.wstring()));
    }
    FAIL_FAST();
}

// Calls finished on a background thread.
void InstallThisVersion(InstallationServices services, StartOptions options, std::function<void()> finished)
{
    ShellThread& thread = services.thread;
    thread.Post([services = std::move(services), installation = options.installation.value(),
                 opensWindow = options.opensWindow, finished = std::move(finished)] {
        const auto finish = wil::scope_exit([&] { finished(); });
        WaitForProcess(installation.processId);

        const std::filesystem::path folder = installation.program.parent_path();
        // One that goes on nevertheless keeps its file in use, and the installation leaves the old version.
        for (const std::wstring& companion : services.companions)
        {
            WaitForProgram(folder / AppFolderName / companion, LongestCompanionEnd);
        }
        const auto failure = UpdateInstaller{services.program, services.files}.Install(
            ProgramDirectory().parent_path(), folder);
        if (failure)
        {
            services.errors.Report(ErrorContext, Describe(*failure));
            if (failure->remaining == InstallationFailure::Remaining::Incomplete)
            {
                return;
            }
        }
        // Also without a window, because this program cannot remove its own folder.
        const StartOptions next{.finishedInstaller = GetCurrentProcessId(), .opensWindow = opensWindow};
        if (const auto error = StartProgram(installation.program, next.Arguments()))
        {
            services.errors.Report(ErrorContext, error->Message());
        }
    });
}

} // namespace

bool ContinueUpdate(InstallationServices services, const StartOptions& options, UpdateViewModel& updates,
                    std::function<void()> exit)
{
    if (options.installation)
    {
        const auto dispatcher = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
        InstallThisVersion(std::move(services), options, [exit = std::move(exit), dispatcher] {
            WI_VERIFY(dispatcher.TryEnqueue([exit] { exit(); }));
        });
        return true;
    }
    if (options.finishedInstaller)
    {
        updates.RemoveDownload(*options.finishedInstaller,
                               options.opensWindow ? std::function<void()>{[] {}} : std::move(exit));
    }
    return !options.opensWindow;
}

} // namespace slipway
