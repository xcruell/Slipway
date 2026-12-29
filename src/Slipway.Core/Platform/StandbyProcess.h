#pragma once

#include <filesystem>
#include <functional>
#include <optional>

#include "Slipway.Core/Domain/FileError.h"
#include "Slipway.Core/Platform/ProgramFolders.h"
#include "Slipway.Core/Platform/SingleInstance.h"

namespace slipway
{

// A process of a program that has everything ready but shows nothing. The next start shows its window instead
// of building a new one. There is at most one per user. Belongs to a thread with a message loop.
class StandbyProcess
{
public:
    // Whether a waiting process has taken over this start. This one then has nothing left to do.
    [[nodiscard]] static bool TakesOver(const ProgramIdentity& program);
    // Returns when the waiting process is gone, or refuses to end.
    static void End(const ProgramIdentity& program);
    // For the next start of this program, replacing the waiting process if there is one.
    [[nodiscard]] static std::optional<FileError> Start(const ProgramIdentity& program);

    // For the process that waits. settings is a file that must not change in the meantime.
    StandbyProcess(const ProgramIdentity& program, std::filesystem::path settings);

    // False if another process is waiting already. This one then has to end.
    [[nodiscard]] bool IsOnly() const noexcept;

    // Call it when everything is prepared. show runs once, at the next start. end runs instead if the process
    // is no longer wanted, or if what it has prepared is out of date. A normal start then follows.
    void Wait(std::function<void()> show, std::function<void()> end,
              SingleInstance::UnexpectedErrorHandler onUnexpectedError);

private:
    std::filesystem::path m_program;
    std::filesystem::path m_settings;
    std::filesystem::file_time_type m_settingsTime;
    // The next start has got the window.
    bool m_isTaken{};
    SingleInstance m_instance;
};

} // namespace slipway
