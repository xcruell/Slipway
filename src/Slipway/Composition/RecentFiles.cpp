#include "pch.h"
#include "Slipway/Composition/RecentFiles.h"

#include "Slipway.Core/Domain/RecentPaths.h"

namespace slipway
{

RecentFiles::RecentFiles(UserSettings& settings) noexcept : m_settings{settings} {}

const std::vector<std::wstring>& RecentFiles::All() const noexcept
{
    return m_settings.Current().recentFiles;
}

void RecentFiles::Add(const std::wstring& path)
{
    m_settings.Change([&](Settings& settings) { PutFirst(settings.recentFiles, path, Most); });
}

void RecentFiles::Remove(const std::wstring& path)
{
    // A copy, because path may be one of them.
    m_settings.Change([path = path](Settings& settings) { RemovePath(settings.recentFiles, path); });
}

void RecentFiles::Clear()
{
    m_settings.Change([](Settings& settings) { settings.recentFiles.clear(); });
}

} // namespace slipway
