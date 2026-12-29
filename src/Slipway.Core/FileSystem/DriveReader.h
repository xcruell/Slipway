#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "Slipway.Core/Domain/Result.h"

namespace slipway
{

enum class DriveKind
{
    Local,
    Network,
};

// root has the form of Drive::root. Fast, because it does not access the drive.
[[nodiscard]] DriveKind KindOfDrive(const std::wstring& root);

struct Drive
{
    // For example C:\ or \\server\share\.
    std::wstring root;
    DriveKind kind{};
    // Only network locations without a drive letter have a name of their own.
    std::wstring name;

    [[nodiscard]] bool operator==(const Drive&) const = default;
};

struct DriveSpace
{
    // The name the user gave the drive. Often empty.
    std::wstring label;
    uint64_t total{};
    uint64_t free{};
};

struct DriveList
{
    std::vector<Drive> drives;
    // Why a network location is missing, for example because its shortcut is damaged. The first one is
    // enough.
    std::optional<FileError> error;
};

// All local drives. If wanted, also network drives and the network locations the user has added in Windows.
// Fast, because it accesses neither the drives nor the network.
[[nodiscard]] DriveList ListDrives(bool includesNetwork);

// The part of ListDrives for the folder in which Windows stores network locations.
[[nodiscard]] DriveList ListNetworkLocations(const std::filesystem::path& folder);

// Blocks, for unreachable network drives even for many seconds. Never call it on the UI thread.
[[nodiscard]] Result<DriveSpace> ReadDriveSpace(const Drive& drive);

} // namespace slipway
