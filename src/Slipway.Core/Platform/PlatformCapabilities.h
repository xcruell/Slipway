#pragma once

namespace slipway
{

// The only place that asks which Windows version is running.
// Callers ask for a feature, never for a version number.
class PlatformCapabilities
{
public:
    [[nodiscard]] static PlatformCapabilities Detect();

    explicit PlatformCapabilities(unsigned long windowsBuild) noexcept;

    // Windows draws a thin line around windows and lets us switch it off (Windows 11 and later).
    [[nodiscard]] bool CanHideSystemWindowBorder() const noexcept;

    // Windows rounds the corners of windows itself (Windows 11 and later).
    [[nodiscard]] bool RoundsWindowCorners() const noexcept;

    // A documented way to show the desktop behind a window in it (Windows 11 and later).
    [[nodiscard]] bool OffersDesktopPicture() const noexcept;

    [[nodiscard]] unsigned long WindowsBuild() const noexcept;

private:
    unsigned long m_windowsBuild;
};

} // namespace slipway
