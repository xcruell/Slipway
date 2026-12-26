#include "pch.h"
#include "Slipway/Window/WindowShadow.h"

namespace slipway
{

namespace
{

constexpr const wchar_t* ClassName = L"SlipwayWindowShadow";

// In device-independent pixels.
constexpr int BlurRadius = 26;
constexpr int VerticalOffset = 4;
constexpr double Opacity = 0.36;
constexpr BYTE InactiveOpacity = 140;

int Scale(int value, UINT dpi)
{
    return MulDiv(value, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI);
}

// Distance of a point to the edge of a rounded rectangle at the origin. Negative inside.
double DistanceToRoundedRect(double x, double y, SIZE size, double radius)
{
    const double outsideX = std::abs(x - size.cx / 2.0) - (size.cx / 2.0 - radius);
    const double outsideY = std::abs(y - size.cy / 2.0) - (size.cy / 2.0 - radius);
    return std::hypot(std::max(outsideX, 0.0), std::max(outsideY, 0.0)) +
           std::min(std::max(outsideX, outsideY), 0.0) - radius;
}

} // namespace

WindowShadow::WindowShadow(HWND owner) : m_owner{owner}
{
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = ClassName;
    // Another window may have registered the class already.
    THROW_LAST_ERROR_IF(!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS);

    for (Strip& strip : m_strips)
    {
        THROW_LAST_ERROR_IF_NULL(CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, ClassName, nullptr,
            WS_POPUP | WS_DISABLED, 0, 0, 0, 0, owner, nullptr, windowClass.hInstance, &strip));
    }
}

WindowShadow::~WindowShadow()
{
    for (const Strip& strip : m_strips)
    {
        if (strip.hwnd)
        {
            LOG_IF_WIN32_BOOL_FALSE(DestroyWindow(strip.hwnd));
        }
    }
}

LRESULT CALLBACK WindowShadow::WindowProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) noexcept
{
    if (message == WM_NCCREATE)
    {
        const auto strip =
            static_cast<Strip*>(reinterpret_cast<const CREATESTRUCTW*>(lParam)->lpCreateParams);
        strip->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(strip));
    }
    else if (message == WM_SHOWWINDOW && lParam == SW_PARENTOPENING)
    {
        // Windows would show the shadow at once, while the owner is still on its way out of the taskbar.
        return 0;
    }
    else if (message == WM_NCDESTROY)
    {
        reinterpret_cast<Strip*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA))->hwnd = nullptr;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void WindowShadow::Update(int cornerRadius)
{
    RECT bounds{};
    THROW_IF_WIN32_BOOL_FALSE(GetWindowRect(m_owner, &bounds));
    const UINT dpi = GetDpiForWindow(m_owner);
    const bool hasNewAppearance = cornerRadius != m_cornerRadius || dpi != m_dpi;
    if (!m_isVisible || hasNewAppearance || !EqualRect(&bounds, &m_ownerBounds))
    {
        m_ownerBounds = bounds;
        m_cornerRadius = cornerRadius;
        m_dpi = dpi;
        Layout(hasNewAppearance);
        m_isVisible = true;
    }
}

void WindowShadow::SetActive(bool isActive)
{
    if (m_isActive != isActive)
    {
        m_isActive = isActive;
        ApplyOpacity();
    }
}

void WindowShadow::SetStrength(double strength)
{
    m_strength = strength;
    ApplyOpacity();
}

BLENDFUNCTION WindowShadow::Blending() const
{
    const BYTE opacity = m_isActive ? BYTE{255} : InactiveOpacity;
    return {AC_SRC_OVER, 0, static_cast<BYTE>(std::lround(opacity * m_strength)), AC_SRC_ALPHA};
}

void WindowShadow::ApplyOpacity() const
{
    BLENDFUNCTION blend = Blending();
    for (const Strip& strip : m_strips)
    {
        // Without a picture yet, drawing it applies the opacity.
        if (strip.hwnd && !IsRectEmpty(&strip.bounds))
        {
            THROW_IF_WIN32_BOOL_FALSE(UpdateLayeredWindow(strip.hwnd, nullptr, nullptr, nullptr, nullptr,
                                                          nullptr, 0, &blend, ULW_ALPHA));
        }
    }
}

void WindowShadow::Hide()
{
    for (const Strip& strip : m_strips)
    {
        if (strip.hwnd)
        {
            ShowWindow(strip.hwnd, SW_HIDE);
        }
    }
    m_isVisible = false;
}

void WindowShadow::Layout(bool hasNewAppearance)
{
    const int margin = Scale(BlurRadius, m_dpi);
    const int width = m_ownerBounds.right - m_ownerBounds.left;
    const int height = m_ownerBounds.bottom - m_ownerBounds.top;
    // Up to here, the shadow is influenced by the corners. Beyond, it is the same along the whole edge.
    const int corner = m_cornerRadius + Scale(VerticalOffset, m_dpi);
    const int top = std::min(corner, height / 2);
    const int bottom = std::max(height - corner, top);
    // In a tiny window, the corners influence each other.
    const bool isTiny = std::min(width, height) < 2 * corner;

    const RECT layout[]{
        {-margin, -margin, width + margin, top},
        {-margin, bottom, width + margin, height + margin},
        {-margin, top, 0, bottom},
        {width, top, width + margin, bottom},
    };
    for (size_t index = 0; index < m_strips.size(); ++index)
    {
        Strip& strip = m_strips[index];
        if (!strip.hwnd)
        {
            continue;
        }
        const RECT& bounds = layout[index];
        const bool hasNewSize = bounds.right - bounds.left != strip.bounds.right - strip.bounds.left ||
                                bounds.bottom - bounds.top != strip.bounds.bottom - strip.bounds.top;
        strip.bounds = bounds;
        if (hasNewSize || hasNewAppearance || isTiny)
        {
            Draw(strip);
        }
        // Not ShowWindow: it also changes the order of the windows, and the owner could no longer stay on
        // top.
        THROW_IF_WIN32_BOOL_FALSE(SetWindowPos(
            strip.hwnd, nullptr, m_ownerBounds.left + bounds.left, m_ownerBounds.top + bounds.top, 0, 0,
            SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW));
    }
}

uint32_t WindowShadow::PixelAt(int column, int row) const
{
    const SIZE owner{m_ownerBounds.right - m_ownerBounds.left, m_ownerBounds.bottom - m_ownerBounds.top};
    const int offset = Scale(VerticalOffset, m_dpi);
    const double x = column + 0.5;
    const double y = row + 0.5;
    // Leaves out the window itself. Reaches slightly under its smooth edge, so that no gap shines through.
    const double visible = std::clamp(DistanceToRoundedRect(x, y, owner, m_cornerRadius) + 1.0, 0.0, 1.0);
    const double distance = DistanceToRoundedRect(x, y - offset, owner, m_cornerRadius);
    const double fade = std::clamp(1.0 - distance / (Scale(BlurRadius, m_dpi) - offset), 0.0, 1.0);
    const auto alpha = static_cast<uint32_t>(std::lround(255 * Opacity * fade * fade * fade * visible));
    // Black, multiplied by its opacity, is only the opacity.
    return alpha << 24;
}

void WindowShadow::Draw(const Strip& strip) const
{
    SIZE size{strip.bounds.right - strip.bounds.left, strip.bounds.bottom - strip.bounds.top};
    if (size.cy == 0)
    {
        return;
    }
    BITMAPINFO format{};
    format.bmiHeader.biSize = sizeof(format.bmiHeader);
    format.bmiHeader.biWidth = size.cx;
    format.bmiHeader.biHeight = -size.cy; // negative: top row first
    format.bmiHeader.biPlanes = 1;
    format.bmiHeader.biBitCount = 32;
    format.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    const wil::unique_hbitmap bitmap{CreateDIBSection(nullptr, &format, DIB_RGB_COLORS, &bits, nullptr, 0)};
    THROW_LAST_ERROR_IF_NULL(bitmap);
    auto* const pixels = static_cast<uint32_t*>(bits);

    // Only the parts near a corner are calculated. Between them, every row or column looks the same.
    const int corner = Scale(BlurRadius, m_dpi) + m_cornerRadius;
    const int left = std::min(corner, static_cast<int>(size.cx) / 2);
    const int right = std::max(static_cast<int>(size.cx) - corner, left);
    const bool isBesideOwner = &strip == &m_strips[2] || &strip == &m_strips[3];
    for (int row = 0; row < size.cy; ++row)
    {
        uint32_t* const line = pixels + static_cast<size_t>(row) * size.cx;
        if (isBesideOwner && row > 0)
        {
            std::copy_n(pixels, size.cx, line);
            continue;
        }
        const auto pixelAt = [&](int column) {
            return PixelAt(strip.bounds.left + column, strip.bounds.top + row);
        };
        for (int column = 0; column < left; ++column)
        {
            line[column] = pixelAt(column);
        }
        if (left < right)
        {
            std::fill(line + left, line + right, pixelAt(left));
        }
        for (int column = right; column < size.cx; ++column)
        {
            line[column] = pixelAt(column);
        }
    }

    const wil::unique_hdc deviceContext{CreateCompatibleDC(nullptr)};
    THROW_LAST_ERROR_IF_NULL(deviceContext);
    const auto selection = wil::SelectObject(deviceContext.get(), bitmap.get());
    POINT origin{};
    BLENDFUNCTION blend = Blending();
    THROW_IF_WIN32_BOOL_FALSE(UpdateLayeredWindow(strip.hwnd, nullptr, nullptr, &size, deviceContext.get(),
                                                  &origin, 0, &blend, ULW_ALPHA));
}

} // namespace slipway
