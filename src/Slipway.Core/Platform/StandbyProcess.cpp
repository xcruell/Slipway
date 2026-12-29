#include "Slipway.Core/Platform/StandbyProcess.h"

#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <Windows.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Platform/ProgramStart.h"
#include "Slipway.Core/Updates/StartOptions.h"

namespace slipway
{

namespace
{

constexpr const wchar_t* ShowMessage = L"show";
constexpr const wchar_t* EndMessage = L"end";
constexpr DWORD LongestEnd = 3000;

std::wstring NameOf(const ProgramIdentity& program)
{
    return std::wstring{program.name} + L".Standby";
}

// Itself, not the launcher.
std::filesystem::path FileOf(const ProgramIdentity& program)
{
    return ProgramDirectory() / ProgramFileName(program);
}

// The oldest time if there is no such file.
std::filesystem::file_time_type TimeOf(const std::filesystem::path& file)
{
    std::error_code error;
    const auto time = std::filesystem::last_write_time(file, error);
    return error ? std::filesystem::file_time_type::min() : time;
}

} // namespace

bool StandbyProcess::TakesOver(const ProgramIdentity& program)
{
    return SingleInstance{NameOf(program)}.HandOver(
        std::vector<std::wstring>{ShowMessage, FileOf(program).wstring()});
}

void StandbyProcess::End(const ProgramIdentity& program)
{
    const SingleInstance instance{NameOf(program)};
    const auto processId = instance.FirstProcess();
    if (!processId)
    {
        return;
    }
    const wil::unique_process_handle process{OpenProcess(SYNCHRONIZE, FALSE, *processId)};
    if (process && instance.HandOver(std::vector<std::wstring>{EndMessage}))
    {
        THROW_LAST_ERROR_IF(WaitForSingleObject(process.get(), LongestEnd) == WAIT_FAILED);
    }
}

std::optional<FileError> StandbyProcess::Start(const ProgramIdentity& program)
{
    End(program);
    return StartProgram(FileOf(program), StartOptions{.isStandby = true}.Arguments());
}

StandbyProcess::StandbyProcess(const ProgramIdentity& program, std::filesystem::path settings)
    : m_program{FileOf(program)}, m_settings{std::move(settings)}, m_instance{NameOf(program)}
{
}

bool StandbyProcess::IsOnly() const noexcept
{
    return m_instance.IsFirst();
}

void StandbyProcess::Wait(std::function<void()> show, std::function<void()> end,
                          SingleInstance::UnexpectedErrorHandler onUnexpectedError)
{
    m_settingsTime = TimeOf(m_settings);
    m_instance.Receive(
        [this, show = std::move(show), end = std::move(end)](const std::vector<std::wstring>& message) {
            if (message.size() == 2 && message[0] == ShowMessage)
            {
                // After an update by hand, the user has started another version.
                if (!m_isTaken && message[1] == m_program.wstring() && TimeOf(m_settings) == m_settingsTime)
                {
                    m_isTaken = true;
                    show();
                    return;
                }
                if (const auto error =
                        StartProgram(message[1], StartOptions{.skipsStandby = true}.Arguments()))
                {
                    THROW_WIN32(error->code);
                }
            }
            if (!m_isTaken)
            {
                end();
            }
        },
        std::move(onUnexpectedError));
}

} // namespace slipway
