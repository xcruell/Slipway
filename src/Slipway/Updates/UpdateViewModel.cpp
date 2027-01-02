#include "pch.h"
#include "Slipway/Updates/UpdateViewModel.h"

#include "Slipway/Composition/UiThread.h"
#include "Slipway.Core/Domain/FileSize.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway.Core/Platform/ProgramStart.h"
#include "Slipway.Core/Platform/StandbyProcess.h"
#include "Slipway.Core/Updates/StartOptions.h"
#include "Slipway.Core/Updates/UpdateInstaller.h"

namespace slipway
{

namespace
{

constexpr const wchar_t* ErrorContext = L"Update";

} // namespace

template <typename Handler> auto UpdateViewModel::OnUiThread(Handler handler)
{
    // While the program ends, callbacks may arrive after this object is gone. They must not use it before
    // they are on the UI thread. By then the queue is closed, and TryEnqueue returns false.
    return [this, dispatcher = m_dispatcher, handler = std::move(handler)](auto argument) {
        PostToUiThread(dispatcher, [this, handler, argument = std::move(argument)] {
            m_errors.Guard(ErrorContext, [&] { handler(argument); });
        });
    };
}

UpdateViewModel::UpdateViewModel(const ProgramIdentity& program, const VersionNumber& current,
                                 UpdateService& service, ErrorReporter& errors)
    : m_program{program}, m_service{service}, m_errors{errors},
      m_dispatcher{winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread()},
      m_current{current}, m_programFolder{ProgramDirectory().parent_path()},
      m_canInstall{UpdateInstaller::IsProgramFolder(m_program, m_programFolder)}
{
}

UpdateViewModel::~UpdateViewModel()
{
    // Otherwise closing the program would wait for the whole download.
    m_stop.request_stop();
}

std::wstring UpdateViewModel::Status() const
{
    const Texts& texts = CurrentTexts();
    switch (m_step)
    {
    case Step::NotSearched:
        return texts.updateNotSearched(m_program.name);
    case Step::Searching:
        return texts.updateSearching();
    case Step::NothingPublished:
        return texts.updateNothingPublished();
    case Step::UpToDate:
        return texts.updateUpToDate();
    case Step::Found:
        return m_canInstall ? texts.updateFound(m_release->version.Text(), FormatSize(m_release->size))
                            : texts.updateFoundSelfBuilt(m_release->version.Text(), m_program.name,
                                                         m_program.repository);
    case Step::Downloading:
        return texts.updateDownloading(m_release->version.Text(), m_percent);
    case Step::Downloaded:
        return texts.updateDownloaded(m_release->version.Text(), texts.installAndRestart(), m_program.name);
    case Step::Blocked:
        return texts.updateBlocked(m_program.name);
    case Step::Installing:
        return texts.updateInstalling(m_program.name);
    case Step::Failed:
        return m_failure;
    }
    FAIL_FAST();
}

std::wstring UpdateViewModel::NextStepName() const
{
    const Texts& texts = CurrentTexts();
    if (m_step == Step::Downloading || (m_step == Step::Found && m_canInstall))
    {
        return texts.download();
    }
    if (IsDownloaded() || m_step == Step::Installing)
    {
        return texts.installAndRestart();
    }
    return texts.searchForUpdates();
}

bool UpdateViewModel::CanGoOn() const noexcept
{
    return m_step != Step::Searching && m_step != Step::Downloading && m_step != Step::Installing;
}

void UpdateViewModel::GoOn(std::function<void()> const& closeProgram)
{
    if (IsDownloaded())
    {
        Install(closeProgram);
    }
    else if (m_step == Step::Found && m_canInstall)
    {
        Download();
    }
    else if (CanGoOn())
    {
        Search();
    }
}

void UpdateViewModel::RemoveDownload(unsigned long processId, std::function<void()> finished)
{
    m_service.RemoveDownload(
        processId, OnUiThread([this, finished = std::move(finished)](const std::optional<FileError>& error) {
            if (error)
            {
                // The files are in nobody's way, and the next update removes them.
                m_errors.Log(L"Remove download", error->Message());
            }
            finished();
        }));
}

winrt::event_token UpdateViewModel::Changed(ChangedHandler const& handler)
{
    return m_changed.add(handler);
}

void UpdateViewModel::Changed(winrt::event_token const& token) noexcept
{
    m_changed.remove(token);
}

void UpdateViewModel::Search()
{
    GoTo(Step::Searching);
    m_service.FindLatest(m_stop.get_token(), OnUiThread([this](const Result<std::optional<Release>>& found) {
                             if (!found.HasValue())
                             {
                                 Fail(found.Error());
                                 return;
                             }
                             m_release = found.Value();
                             if (!m_release)
                             {
                                 GoTo(Step::NothingPublished);
                                 return;
                             }
                             GoTo(m_release->version > m_current ? Step::Found : Step::UpToDate);
                         }));
}

void UpdateViewModel::Download()
{
    m_percent = 0;
    GoTo(Step::Downloading);
    const auto progress = OnUiThread([this](int percent) {
        m_percent = percent;
        m_changed();
    });
    const auto completed = OnUiThread([this](const Result<std::filesystem::path>& folder) {
        if (!folder.HasValue())
        {
            Fail(folder.Error());
            return;
        }
        m_downloaded = folder.Value();
        GoTo(Step::Downloaded);
    });
    m_service.Download(*m_release, m_stop.get_token(), progress, completed);
}

void UpdateViewModel::Install(std::function<void()> const& closeProgram)
{
    // Has no window, but would keep the files in use.
    StandbyProcess::End(m_program);
    if (HasOtherWindows())
    {
        GoTo(Step::Blocked);
        return;
    }
    if (const auto error = StartInstaller(true))
    {
        Fail(*error);
        return;
    }
    GoTo(Step::Installing);
    closeProgram();
}

bool UpdateViewModel::IsDownloaded() const noexcept
{
    return m_step == Step::Downloaded || m_step == Step::Blocked;
}

bool UpdateViewModel::HasOtherWindows() const
{
    return IsRunningElsewhere(m_programFolder / AppFolderName / ProgramFileName(m_program));
}

std::optional<FileError> UpdateViewModel::StartInstaller(bool opensWindow) const
{
    const StartOptions options{
        .installation =
            StartOptions::Installation{m_programFolder / ProgramFileName(m_program), GetCurrentProcessId()},
        .opensWindow = opensWindow};
    return StartProgram(m_downloaded / AppFolderName / ProgramFileName(m_program), options.Arguments());
}

bool UpdateViewModel::InstallAfterClosing()
{
    if (!IsDownloaded() || IsWindowsShuttingDown())
    {
        return m_step == Step::Installing;
    }
    StandbyProcess::End(m_program);
    if (HasOtherWindows())
    {
        return false;
    }
    if (const auto error = StartInstaller(false))
    {
        m_errors.Report(ErrorContext, error->Message());
        return false;
    }
    return true;
}

void UpdateViewModel::GoTo(Step step)
{
    m_step = step;
    m_changed();
}

void UpdateViewModel::Fail(const FileError& error)
{
    m_failure = error.Message();
    GoTo(Step::Failed);
}

} // namespace slipway
