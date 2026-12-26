#pragma once

namespace slipway
{

// Draws the shadow of a window with rounded corners. Needed on Windows 10, whose own shadow always comes with
// a rectangular frame that stays visible in the corners.
//
// Consists of four narrow windows around the owner, because the time to draw one depends on its area, and the
// shadow is drawn again for every step while the owner is resized. Windows keeps them directly above the
// owner, also when switching virtual desktops, and the mouse goes through them.
class WindowShadow
{
public:
    explicit WindowShadow(HWND owner);
    ~WindowShadow();
    WindowShadow(const WindowShadow&) = delete;
    WindowShadow& operator=(const WindowShadow&) = delete;

    // Adapts the shadow to the current position and size of the owner. cornerRadius is in physical pixels.
    void Update(int cornerRadius);
    void SetActive(bool isActive);
    // From 0, invisible, to 1. For fading in.
    void SetStrength(double strength);
    void Hide();

private:
    struct Strip
    {
        // Null as soon as Windows has destroyed it, which happens together with the owner.
        HWND hwnd{};
        // Relative to the owner, in pixels.
        RECT bounds{};
    };

    static LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) noexcept;
    void Layout(bool hasNewAppearance);
    void Draw(const Strip& strip) const;
    void ApplyOpacity() const;
    [[nodiscard]] BLENDFUNCTION Blending() const;
    [[nodiscard]] uint32_t PixelAt(int x, int y) const;

    HWND m_owner{};
    // Top, bottom, left, right. Top and bottom include the corners.
    std::array<Strip, 4> m_strips;
    RECT m_ownerBounds{};
    int m_cornerRadius{};
    UINT m_dpi{};
    bool m_isActive{true};
    double m_strength{1};
    bool m_isVisible{false};
};

} // namespace slipway
