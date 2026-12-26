#pragma once

#include "Slipway/Composition/UserSettings.h"

namespace slipway
{

// The files that were opened last, the newest first. They may not exist any more. Use it only on the UI
// thread.
class RecentFiles
{
public:
    static constexpr size_t Most = 12;

    explicit RecentFiles(UserSettings& settings) noexcept;

    [[nodiscard]] const std::vector<std::wstring>& All() const noexcept;
    void Add(const std::wstring& path);
    void Remove(const std::wstring& path);
    void Clear();

private:
    UserSettings& m_settings;
};

} // namespace slipway
