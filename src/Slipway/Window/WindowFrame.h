#pragma once

#include <winrt/Slipway.h>

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway.Core/Platform/PlatformCapabilities.h"
#include "Slipway/Themes/WindowBackdrop.h"
#include "Slipway/Window/WindowShadow.h"
#include "Slipway.Core/Domain/SavedWindow.h"

namespace slipway
{

// Where a window is, so that another one can take its place.
struct WindowPlace
{
    WINDOWPLACEMENT placement{};
    // Differs from the placement while the window is docked to an edge of the screen.
    RECT bounds{};
};

// Replaces the Windows title bar and border of one window, while Windows keeps handling moving, resizing,
// snapping, the shadow and the system menu. The only place in the app that works with window handles.
//
// The client area is stretched over the whole window (WM_NCCALCSIZE). Which parts of it behave like a title
// bar, a border or the maximize button is declared to Windows through InputNonClientPointerSource.
class WindowFrame
{
public:
    // surface fills the whole window and paints its background.
    WindowFrame(winrt::Microsoft::UI::Xaml::Window const& window,
                winrt::Microsoft::UI::Xaml::Controls::Grid const& surface,
                winrt::Slipway::WindowTitleBar const& titleBar, const PlatformCapabilities& platform,
                ErrorReporter& errors);
    ~WindowFrame();
    WindowFrame(const WindowFrame&) = delete;
    WindowFrame& operator=(const WindowFrame&) = delete;

    // What is visible behind transparent parts of the content.
    [[nodiscard]] const winrt::com_ptr<WindowBackdrop>& Backdrop() const noexcept;

    [[nodiscard]] WindowPlace Place() const;
    // Only before the window is shown. It then appears there without an animation, and arrived runs.
    void TakePlace(const WindowPlace& place, std::function<void()> arrived);
    // Instead of showing the window: draws it, but keeps it invisible, also in the taskbar.
    void Prepare();
    // Shows a prepared window.
    void Appear();
    // Also if it is minimized.
    void ComeToFront() const;
    // For the next start.
    [[nodiscard]] SavedWindow Position() const;
    // Only before the window is shown. Does nothing without a position.
    void Restore(const std::optional<SavedWindow>& position) const;
    // mayClose runs whenever the user wants to close the window, and prevents that by returning false. It
    // then has to close the window itself later.
    void AskBeforeClosing(std::function<bool()> mayClose);
    // For opening, closing and minimizing. One window takes the place of another without them.
    void SkipAnimations(bool isSkipping) const;

private:
    static LRESULT CALLBACK SubclassProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                              UINT_PTR subclassId, DWORD_PTR self) noexcept;
    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    void ShowIcon();
    // Keeps the window invisible until its first complete picture is ready.
    void HideUntilDrawn();
    [[nodiscard]] bool IsDrawn() const noexcept;
    void Reveal();
    // Closes the window at the end of a short animation.
    void Leave();
    [[nodiscard]] LRESULT WithoutTitleBar(UINT message, WPARAM wParam, LPARAM lParam) const;
    void RemoveSystemFrame();
    void MakeBackgroundTransparent();
    void RequestDesktopPicture();
    void ConnectCorners();
    static LRESULT CALLBACK EdgeInputProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                               UINT_PTR subclassId, DWORD_PTR self) noexcept;
    void ConnectButtons();
    void ConnectMaximizeRegion();
    void ObserveLayout();
    void Disconnect();

    void Update();
    void UpdateCorners();
    void UpdateShape();
    void ClipCorners();
    void ShowShadowAfterAnimation();
    void FadeShadow();
    [[nodiscard]] bool HasRegions() const;
    [[nodiscard]] int BorderThickness() const;
    [[nodiscard]] winrt::Windows::Graphics::RectInt32 ButtonBounds(
        winrt::Microsoft::UI::Xaml::FrameworkElement const& button) const;
    void UpdateRegions();
    // Everything in the title bar that is not a control moves the window.
    void UpdateControlRegions();
    void ToggleMaximized();
    void SetMaximizeButtonState(const wchar_t* state);
    [[nodiscard]] winrt::Windows::Graphics::RectInt32 PixelBounds(
        winrt::Microsoft::UI::Xaml::FrameworkElement const& element) const;

    // Weak, because the window owns this object.
    winrt::weak_ref<winrt::Microsoft::UI::Xaml::Window> m_window;
    winrt::Microsoft::UI::Xaml::Controls::Grid m_surface;
    winrt::Slipway::WindowTitleBar m_titleBar;
    const PlatformCapabilities& m_platform;
    ErrorReporter& m_errors;
    HWND m_hwnd{};
    winrt::com_ptr<WindowBackdrop> m_backdrop{winrt::make_self<WindowBackdrop>()};
    // For the taskbar and Alt+Tab.
    wil::unique_hicon m_largeIcon;
    wil::unique_hicon m_smallIcon;
    bool m_isMovingOrSizing{false};
    bool m_isHidden{false};
    int m_drawnFrames{};
    bool m_isPrepared{false};
    std::function<bool()> m_mayClose;
    // Runs from the wish to close the window until it closes.
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_leaving{nullptr};
    // Empty unless the window takes the place of another one.
    std::function<void()> m_arrived;
    std::vector<winrt::Windows::Graphics::RectInt32> m_usableRegions;
    // Belongs to InputNonClientPointerSource. Only used together with m_shadow.
    HWND m_edgeInput{};
    // Only where Windows does not round the corners itself.
    std::unique_ptr<WindowShadow> m_shadow;
    bool m_wasMinimized{false};
    // Runs while the shadow waits for the window, or fades in.
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_shadowTimer{nullptr};
    double m_shadowStrength{1};
    SIZE m_shapeSize{};
    int m_shapeRadius{};
    winrt::Microsoft::UI::Windowing::AppWindow m_appWindow{nullptr};
    winrt::Microsoft::UI::Windowing::OverlappedPresenter m_presenter{nullptr};
    winrt::Microsoft::UI::Input::InputNonClientPointerSource m_nonClientInput{nullptr};

    // Unsubscribe automatically when this object is destroyed.
    winrt::Microsoft::UI::Xaml::Controls::Primitives::ButtonBase::Click_revoker m_minimizeClick;
    winrt::Microsoft::UI::Xaml::Controls::Primitives::ButtonBase::Click_revoker m_maximizeClick;
    winrt::Microsoft::UI::Xaml::Controls::Primitives::ButtonBase::Click_revoker m_closeClick;
    winrt::Microsoft::UI::Xaml::FrameworkElement::Loaded_revoker m_titleBarLoaded;
    winrt::Microsoft::UI::Xaml::FrameworkElement::SizeChanged_revoker m_titleBarSizeChanged;
    winrt::Microsoft::UI::Xaml::FrameworkElement::LayoutUpdated_revoker m_layoutUpdated;
    winrt::Microsoft::UI::Xaml::XamlRoot::Changed_revoker m_xamlRootChanged;
    winrt::Microsoft::UI::Xaml::Media::CompositionTarget::Rendering_revoker m_rendering;

    // AppWindow and InputNonClientPointerSource have no weak references, which revokers need. Disconnect
    // unsubscribes these.
    winrt::event_token m_shadowTick;
    winrt::event_token m_leavingTick;
    winrt::event_token m_appWindowChanged;
    winrt::event_token m_nonClientEntered;
    winrt::event_token m_nonClientExited;
    winrt::event_token m_nonClientPressed;
    winrt::event_token m_nonClientReleased;
};

} // namespace slipway
