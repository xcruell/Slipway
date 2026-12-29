#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace slipway
{

// What the program should do at its start apart from opening its window. It only starts itself with these,
// for example the old and the new version each other during an update.
struct StartOptions
{
    // The new version was started from its download folder and replaces the old one.
    struct Installation
    {
        // The launcher of the old version.
        std::filesystem::path program;
        // The old version, which has to end first.
        unsigned long processId{};
    };
    std::optional<Installation> installation;
    // The process that has just installed this version. Its download folder is no longer needed.
    std::optional<unsigned long> finishedInstaller;
    // False if the user has closed the program and does not expect it to come back after the update.
    bool opensWindow{true};
    // Prepares everything for the next start, and waits for it. See StandbyProcess.
    bool isStandby{};
    // The waiting process has started this one because it cannot help.
    bool skipsStandby{};

    // False for a start by the user, whose command line may name files instead.
    [[nodiscard]] bool BelongsToUpdate() const noexcept
    {
        return installation || finishedInstaller;
    }

    [[nodiscard]] static StartOptions Parse(const wchar_t* commandLine);
    // Everything behind the program name.
    [[nodiscard]] std::wstring Arguments() const;
};

} // namespace slipway
