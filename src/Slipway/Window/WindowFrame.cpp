#include "pch.h"
#include "Slipway/Window/WindowFrame.h"

#include "Slipway/Controls/Motion.h"
#include "Slipway/Window/WindowPosition.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Input;
using namespace winrt::Microsoft::UI::Windowing;
using namespace winrt::Microsoft::UI::Xaml;
using winrt::Windows::Graphics::RectInt32;

namespace
{

// Windows does not tell when a window has arrived from the taskbar. Measured on Windows 10: 200 to 250 ms.
constexpr std::chrono::milliseconds RestoreAnimation{250};
constexpr std::chrono::milliseconds ShadowFadeInterval{15};
constexpr double ShadowFadeStep = 0.125;

// Not in the headers of Windows. Sent when a theme draws the title bar or the border.
constexpr UINT WM_NCUAHDRAWCAPTION = 0x00AE;
constexpr UINT WM_NCUAHDRAWFRAME = 0x00AF;

constexpr const wchar_t* ErrorContext = L"Window";

// Width of the invisible strip at the window edge that resizes the window, as in Windows itself.
int ResizeBorderThickness(HWND hwnd)
{
    const UINT dpi = GetDpiForWindow(hwnd);
    return GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi) + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
}

bool HasAutoHideTaskbar(UINT edge, const RECT& monitor)
{
    APPBARDATA data{};
    data.cbSize = sizeof(data);
    data.uEdge = edge;
    data.rc = monitor;
    return SHAppBarMessage(ABM_GETAUTOHIDEBAREX, &data) != 0;
}

// Windows places a maximized window slightly outside the screen, so that its border is hidden. This one has
// no border, so its content has to end exactly at the work area.
RECT MaximizedClientArea(const RECT& windowRect)
{
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    THROW_IF_WIN32_BOOL_FALSE(GetMonitorInfoW(MonitorFromRect(&windowRect, MONITOR_DEFAULTTONEAREST), &info));

    // An auto-hide taskbar only slides in if the window leaves it a few pixels at its edge.
    constexpr int AutoHideTaskbarGap = 2;
    RECT area = info.rcWork;
    if (HasAutoHideTaskbar(ABE_LEFT, info.rcMonitor))
    {
        area.left += AutoHideTaskbarGap;
    }
    if (HasAutoHideTaskbar(ABE_TOP, info.rcMonitor))
    {
        area.top += AutoHideTaskbarGap;
    }
    if (HasAutoHideTaskbar(ABE_RIGHT, info.rcMonitor))
    {
        area.right -= AutoHideTaskbarGap;
    }
    if (HasAutoHideTaskbar(ABE_BOTTOM, info.rcMonitor))
    {
        area.bottom -= AutoHideTaskbarGap;
    }
    return area;
}

// The corners of a rounded window are cut off, which leaves only a few pixels to grab. Near a corner, the
// edges therefore count as corner as well. Returns hit unchanged everywhere else.
LRESULT WidenCorners(LRESULT hit, HWND hwnd, POINT screenPoint)
{
    constexpr int CornerLength = 24;
    if (hit < HTLEFT || hit > HTBOTTOMRIGHT)
    {
        return hit;
    }
    RECT window{};
    THROW_IF_WIN32_BOOL_FALSE(GetWindowRect(hwnd, &window));
    const int length = MulDiv(CornerLength, static_cast<int>(GetDpiForWindow(hwnd)), USER_DEFAULT_SCREEN_DPI);
    const bool isLeft = screenPoint.x < window.left + length;
    const bool isRight = screenPoint.x >= window.right - length;
    if (screenPoint.y < window.top + length)
    {
        return isLeft ? HTTOPLEFT : isRight ? HTTOPRIGHT : hit;
    }
    if (screenPoint.y >= window.bottom - length)
    {
        return isLeft ? HTBOTTOMLEFT : isRight ? HTBOTTOMRIGHT : hit;
    }
    return hit;
}

// Finds what reacts to the mouse in the title bar: buttons and text boxes, but not the space between them.
void CollectControls(DependencyObject const& element, std::vector<FrameworkElement>& controls)
{
    const auto visible = element.try_as<UIElement>();
    if (visible && visible.Visibility() == Visibility::Collapsed)
    {
        return;
    }
    if (element.try_as<Controls::Control>() && !element.try_as<Controls::UserControl>())
    {
        controls.push_back(element.as<FrameworkElement>());
        return;
    }
    const int32_t count = Media::VisualTreeHelper::GetChildrenCount(element);
    for (int32_t index = 0; index < count; ++index)
    {
        CollectControls(Media::VisualTreeHelper::GetChild(element, index), controls);
    }
}

CornerRadius WindowRadius()
{
    return winrt::unbox_value<CornerRadius>(
        Application::Current().Resources().Lookup(winrt::box_value(L"WindowRadius")));
}

} // namespace

WindowFrame::WindowFrame(Window const& window, Controls::Grid const& surface,
                         winrt::Slipway::WindowTitleBar const& titleBar, const PlatformCapabilities& platform,
                         ErrorReporter& errors)
    : m_window{window}, m_surface{surface}, m_titleBar{titleBar}, m_platform{platform}, m_errors{errors},
      m_appWindow{window.AppWindow()}, m_presenter{m_appWindow.Presenter().as<OverlappedPresenter>()},
      m_nonClientInput{InputNonClientPointerSource::GetForWindowId(m_appWindow.Id())}
{
    m_hwnd = winrt::Microsoft::UI::GetWindowFromWindowId(m_appWindow.Id());

    HideUntilDrawn();
    ShowIcon();
    RemoveSystemFrame();
    MakeBackgroundTransparent();
    ConnectButtons();
    ConnectMaximizeRegion();
    ObserveLayout();
    if (m_shadow)
    {
        ConnectCorners();
    }
}

const winrt::com_ptr<WindowBackdrop>& WindowFrame::Backdrop() const noexcept
{
    return m_backdrop;
}

WindowFrame::~WindowFrame()
{
    // Normally the window is destroyed first and has already disconnected this object (WM_DESTROY).
    if (m_hwnd)
    {
        m_errors.Guard(ErrorContext, [&] { Disconnect(); });
    }
}

void WindowFrame::HideUntilDrawn()
{
    // Without this, Windows shows its own title bar on a transparent window until the content is there. A
    // cloaked window is drawn like any other, but does not appear on the screen.
    const BOOL isCloaked = TRUE;
    THROW_IF_FAILED(DwmSetWindowAttribute(m_hwnd, DWMWA_CLOAK, &isCloaked, sizeof(isCloaked)));
    m_isHidden = true;
    m_rendering = Media::CompositionTarget::Rendering(winrt::auto_revoke, [this](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] {
            if (m_titleBar.IsLoaded())
            {
                ++m_drawnFrames;
            }
            if (!IsDrawn())
            {
                return;
            }
            if (m_isPrepared)
            {
                m_rendering.revoke();
            }
            else
            {
                Reveal();
            }
        });
    });
}

bool WindowFrame::IsDrawn() const noexcept
{
    // Counted before a frame is drawn. With the second one, the first is complete.
    return m_drawnFrames >= 2;
}

void WindowFrame::Prepare()
{
    m_isPrepared = true;
    m_appWindow.IsShownInSwitchers(false);
    constexpr bool Activates = false;
    m_appWindow.Show(Activates);
}

void WindowFrame::Appear()
{
    m_isPrepared = false;
    m_appWindow.IsShownInSwitchers(true);
    if (IsDrawn())
    {
        Reveal();
    }
    ComeToFront();
}

void WindowFrame::Reveal()
{
    m_rendering.revoke();
    m_isHidden = false;
    const BOOL isCloaked = FALSE;
    THROW_IF_FAILED(DwmSetWindowAttribute(m_hwnd, DWMWA_CLOAK, &isCloaked, sizeof(isCloaked)));
    if (const auto arrived = std::exchange(m_arrived, nullptr))
    {
        UpdateShape();
        SkipAnimations(false);
        arrived();
        return;
    }
    FadeIn(m_surface);
    if (m_shadow)
    {
        ShowShadowAfterAnimation();
    }
    UpdateShape();
}

void WindowFrame::Leave()
{
    FadeOut(m_surface);
    if (m_shadow)
    {
        m_shadowTimer.Stop();
        m_shadowStrength = 0;
        UpdateShape();
    }
    m_leaving = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().CreateTimer();
    m_leaving.IsRepeating(false);
    m_leaving.Interval(WindowFadeTime);
    m_leavingTick = m_leaving.Tick([this](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] {
            m_leaving.Stop();
            THROW_IF_WIN32_BOOL_FALSE(PostMessageW(m_hwnd, WM_CLOSE, 0, 0));
        });
    });
    m_leaving.Start();
}

LRESULT WindowFrame::WithoutTitleBar(UINT message, WPARAM wParam, LPARAM lParam) const
{
    // Windows paints its title bar with the new text or icon at once, unless it takes the window for
    // invisible.
    const LONG_PTR style = GetWindowLongPtrW(m_hwnd, GWL_STYLE);
    if ((style & WS_VISIBLE) == 0)
    {
        return DefSubclassProc(m_hwnd, message, wParam, lParam);
    }
    SetWindowLongPtrW(m_hwnd, GWL_STYLE, style & ~static_cast<LONG_PTR>(WS_VISIBLE));
    const LRESULT result = DefSubclassProc(m_hwnd, message, wParam, lParam);
    SetWindowLongPtrW(m_hwnd, GWL_STYLE, GetWindowLongPtrW(m_hwnd, GWL_STYLE) | WS_VISIBLE);
    return result;
}

WindowPlace WindowFrame::Place() const
{
    WindowPlace place{.placement{.length = sizeof(WINDOWPLACEMENT)}};
    THROW_IF_WIN32_BOOL_FALSE(GetWindowPlacement(m_hwnd, &place.placement));
    THROW_IF_WIN32_BOOL_FALSE(GetWindowRect(m_hwnd, &place.bounds));
    return place;
}

void WindowFrame::TakePlace(const WindowPlace& place, std::function<void()> arrived)
{
    m_arrived = std::move(arrived);
    SkipAnimations(true);
    if (place.placement.showCmd == SW_SHOWMAXIMIZED)
    {
        THROW_IF_WIN32_BOOL_FALSE(SetWindowPlacement(m_hwnd, &place.placement));
        return;
    }
    const auto move = [&] {
        const RECT& bounds = place.bounds;
        THROW_IF_WIN32_BOOL_FALSE(SetWindowPos(m_hwnd, nullptr, bounds.left, bounds.top,
                                               bounds.right - bounds.left, bounds.bottom - bounds.top,
                                               SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE));
    };
    move();
    // On a screen with another scale, the window has just changed its size to match.
    move();
}

SavedWindow WindowFrame::Position() const
{
    return ReadPosition(m_hwnd);
}

void WindowFrame::ComeToFront() const
{
    if (IsIconic(m_hwnd))
    {
        ShowWindow(m_hwnd, SW_RESTORE);
    }
    if (const auto window = m_window.get())
    {
        window.Activate();
    }
}

void WindowFrame::Restore(const std::optional<SavedWindow>& position) const
{
    if (position)
    {
        RestorePosition(m_hwnd, *position);
    }
}

void WindowFrame::AskBeforeClosing(std::function<bool()> mayClose)
{
    m_mayClose = std::move(mayClose);
}

void WindowFrame::SkipAnimations(bool isSkipping) const
{
    const BOOL isDisabled = isSkipping;
    THROW_IF_FAILED(
        DwmSetWindowAttribute(m_hwnd, DWMWA_TRANSITIONS_FORCEDISABLED, &isDisabled, sizeof(isDisabled)));
}

void WindowFrame::ShowIcon()
{
    const auto load = [&](int widthMetric, int heightMetric) {
        const UINT dpi = GetDpiForWindow(m_hwnd);
        // The first icon in the resources of the program.
        wil::unique_hicon icon{
            static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1), IMAGE_ICON,
                                          GetSystemMetricsForDpi(widthMetric, dpi),
                                          GetSystemMetricsForDpi(heightMetric, dpi), LR_DEFAULTCOLOR))};
        THROW_LAST_ERROR_IF_NULL(icon);
        return icon;
    };
    m_largeIcon = load(SM_CXICON, SM_CYICON);
    m_smallIcon = load(SM_CXSMICON, SM_CYSMICON);
    SendMessageW(m_hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(m_largeIcon.get()));
    SendMessageW(m_hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(m_smallIcon.get()));
}

void WindowFrame::RemoveSystemFrame()
{
    THROW_IF_WIN32_BOOL_FALSE(
        SetWindowSubclass(m_hwnd, SubclassProcedure, 0, reinterpret_cast<DWORD_PTR>(this)));

    if (m_platform.RoundsWindowCorners())
    {
        // Windows draws the shadow only for windows with a frame. One row below the opaque content is enough.
        const MARGINS margins{0, 0, 0, 1};
        THROW_IF_FAILED(DwmExtendFrameIntoClientArea(m_hwnd, &margins));
    }
    else
    {
        // Here such a frame would be a rectangle that stays visible in the rounded corners.
        m_shadow = std::make_unique<WindowShadow>(m_hwnd);
        m_shadowTimer =
            winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().CreateTimer();
        m_shadowTick = m_shadowTimer.Tick(
            [this](auto&&, auto&&) { m_errors.Guard(ErrorContext, [&] { FadeShadow(); }); });
    }

    // DWM draws its own frame behind transparent parts of the window: white by default, almost invisible in
    // dark mode. This is independent of the theme of the program, because the content covers everything else.
    const BOOL useDarkFrame = TRUE;
    THROW_IF_FAILED(
        DwmSetWindowAttribute(m_hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDarkFrame, sizeof(useDarkFrame)));

    if (m_platform.CanHideSystemWindowBorder())
    {
        const COLORREF noBorder = DWMWA_COLOR_NONE;
        THROW_IF_FAILED(DwmSetWindowAttribute(m_hwnd, DWMWA_BORDER_COLOR, &noBorder, sizeof(noBorder)));
    }

    // Makes Windows ask for the client area again (WM_NCCALCSIZE).
    THROW_IF_WIN32_BOOL_FALSE(SetWindowPos(m_hwnd, nullptr, 0, 0, 0, 0,
                                           SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                                               SWP_NOOWNERZORDER | SWP_NOACTIVATE));
}

void WindowFrame::ConnectCorners()
{
    // InputNonClientPointerSource answers for the edges with a window of its own and knows no size for
    // corners.
    m_edgeInput = FindWindowExW(m_hwnd, nullptr, L"InputNonClientPointerSource", nullptr);
    THROW_LAST_ERROR_IF_NULL(m_edgeInput);
    THROW_IF_WIN32_BOOL_FALSE(
        SetWindowSubclass(m_edgeInput, EdgeInputProcedure, 0, reinterpret_cast<DWORD_PTR>(this)));
}

LRESULT CALLBACK WindowFrame::EdgeInputProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                                 UINT_PTR, DWORD_PTR self) noexcept
{
    const LRESULT result = DefSubclassProc(hwnd, message, wParam, lParam);
    if (message == WM_NCHITTEST)
    {
        const auto frame = reinterpret_cast<WindowFrame*>(self);
        LRESULT widened = result;
        frame->m_errors.Guard(ErrorContext, [&] {
            widened = WidenCorners(result, frame->m_hwnd, {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)});
        });
        return widened;
    }
    return result;
}

void WindowFrame::MakeBackgroundTransparent()
{
    // Without this, DWM ignores transparency. The empty region means: no blur, only transparency.
    const wil::unique_hrgn emptyRegion{CreateRectRgn(0, 0, 0, 0)};
    THROW_LAST_ERROR_IF_NULL(emptyRegion);
    DWM_BLURBEHIND transparency{};
    transparency.dwFlags = DWM_BB_ENABLE | DWM_BB_BLURREGION;
    transparency.fEnable = TRUE;
    transparency.hRgnBlur = emptyRegion.get();
    THROW_IF_FAILED(DwmEnableBlurBehindWindow(m_hwnd, &transparency));

    RequestDesktopPicture();
    m_window.get().SystemBackdrop(*m_backdrop);
}

void WindowFrame::RequestDesktopPicture()
{
    // Without this, glass in the window could not see what lies behind the window.
    if (m_platform.OffersDesktopPicture())
    {
        const BOOL isWanted = TRUE;
        THROW_IF_FAILED(
            DwmSetWindowAttribute(m_hwnd, DWMWA_USE_HOSTBACKDROPBRUSH, &isWanted, sizeof(isWanted)));
        return;
    }
    // Windows 10 can do the same, but only through a function that Microsoft has not documented. Many
    // programs depend on it, and Windows 10 does not change any more.
    struct AccentPolicy
    {
        DWORD state;
        DWORD flags;
        DWORD color;
        DWORD animation;
    };
    struct CompositionAttribute
    {
        DWORD attribute;
        void* data;
        SIZE_T size;
    };
    constexpr DWORD HostBackdropState = 5;
    constexpr DWORD AccentPolicyAttribute = 19;
    using SetAttributeFunction = BOOL(WINAPI*)(HWND, CompositionAttribute*);
    const HMODULE user32 = GetModuleHandleW(L"user32.dll");
    THROW_LAST_ERROR_IF_NULL(user32);
    const auto setAttribute = reinterpret_cast<SetAttributeFunction>(
        reinterpret_cast<void*>(GetProcAddress(user32, "SetWindowCompositionAttribute")));
    THROW_LAST_ERROR_IF_NULL(setAttribute);
    AccentPolicy policy{.state = HostBackdropState};
    CompositionAttribute attribute{AccentPolicyAttribute, &policy, sizeof(policy)};
    THROW_IF_WIN32_BOOL_FALSE(setAttribute(m_hwnd, &attribute));
}

void WindowFrame::ConnectButtons()
{
    m_minimizeClick = m_titleBar.MinimizeButton().Click(winrt::auto_revoke, [this](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] { m_presenter.Minimize(); });
    });
    // The mouse reaches the maximize button as a non-client region. This handles the keyboard and screen
    // readers.
    m_maximizeClick = m_titleBar.MaximizeButton().Click(winrt::auto_revoke, [this](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] { ToggleMaximized(); });
    });
    m_closeClick = m_titleBar.CloseButton().Click(winrt::auto_revoke, [this](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] {
            // The same way as with the keyboard or from the taskbar.
            THROW_IF_WIN32_BOOL_FALSE(PostMessageW(m_hwnd, WM_CLOSE, 0, 0));
        });
    });
}

void WindowFrame::ConnectMaximizeRegion()
{
    // Windows 11 shows the snap layouts only over a region that is declared as maximize button. XAML receives
    // no pointer input there, so the appearance and the click are handled here.
    const auto handler = [this](auto action) {
        return [this, action](auto&&, NonClientPointerEventArgs const& args) {
            m_errors.Guard(ErrorContext, [&] {
                if (args.RegionKind() == NonClientRegionKind::Maximize)
                {
                    action(args);
                }
            });
        };
    };
    m_nonClientEntered =
        m_nonClientInput.PointerEntered(handler([this](auto&&) { SetMaximizeButtonState(L"PointerOver"); }));
    m_nonClientExited =
        m_nonClientInput.PointerExited(handler([this](auto&&) { SetMaximizeButtonState(L"Normal"); }));
    m_nonClientPressed =
        m_nonClientInput.PointerPressed(handler([this](auto&&) { SetMaximizeButtonState(L"Pressed"); }));
    m_nonClientReleased =
        m_nonClientInput.PointerReleased(handler([this](NonClientPointerEventArgs const& args) {
            SetMaximizeButtonState(L"Normal");
            if (args.IsPointInRegion())
            {
                ToggleMaximized();
            }
        }));
}

void WindowFrame::ObserveLayout()
{
    const auto update = [this](auto&&, auto&&) { m_errors.Guard(ErrorContext, [&] { Update(); }); };

    m_titleBarLoaded = m_titleBar.Loaded(winrt::auto_revoke, [this, update](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] {
            // Reports changes of the display scale, for example after moving to another monitor.
            m_xamlRootChanged = m_titleBar.XamlRoot().Changed(winrt::auto_revoke, update);
            Update();
        });
    });
    m_titleBarSizeChanged = m_titleBar.SizeChanged(winrt::auto_revoke, update);
    // The controls inside also move on their own, for example while the search box becomes wider.
    m_layoutUpdated = m_titleBar.LayoutUpdated(winrt::auto_revoke, [this](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] {
            if (HasRegions() && !m_isMovingOrSizing)
            {
                UpdateControlRegions();
            }
        });
    });
    m_appWindowChanged = m_appWindow.Changed(update);
}

void WindowFrame::Disconnect()
{
    // XAML may do one more layout after the window is gone.
    m_rendering.revoke();
    m_titleBarLoaded.revoke();
    m_titleBarSizeChanged.revoke();
    m_layoutUpdated.revoke();
    m_xamlRootChanged.revoke();
    if (m_shadowTimer)
    {
        m_shadowTimer.Stop();
        m_shadowTimer.Tick(m_shadowTick);
    }
    if (m_leaving)
    {
        m_leaving.Stop();
        m_leaving.Tick(m_leavingTick);
    }
    if (m_edgeInput)
    {
        THROW_IF_WIN32_BOOL_FALSE(
            RemoveWindowSubclass(std::exchange(m_edgeInput, nullptr), EdgeInputProcedure, 0));
    }
    THROW_IF_WIN32_BOOL_FALSE(RemoveWindowSubclass(std::exchange(m_hwnd, nullptr), SubclassProcedure, 0));
    m_appWindow.Changed(m_appWindowChanged);
    m_nonClientInput.PointerEntered(m_nonClientEntered);
    m_nonClientInput.PointerExited(m_nonClientExited);
    m_nonClientInput.PointerPressed(m_nonClientPressed);
    m_nonClientInput.PointerReleased(m_nonClientReleased);
}

bool WindowFrame::HasRegions() const
{
    // Without layout there are none: before Loaded, and while the window is minimized to nothing.
    return m_titleBar.IsLoaded() && m_presenter.State() != OverlappedPresenterState::Minimized;
}

void WindowFrame::Update()
{
    if (!HasRegions())
    {
        return;
    }
    m_titleBar.IsWindowMaximized(m_presenter.State() == OverlappedPresenterState::Maximized);
    UpdateCorners();
    // Nothing asks for the regions while the mouse holds the window, and setting them slows down every step.
    if (!m_isMovingOrSizing)
    {
        UpdateRegions();
    }
}

void WindowFrame::UpdateCorners()
{
    // Windows 11 rounds windows itself. Maximized and snapped windows have to fill their area completely.
    const bool isRounded = m_shadow && !IsZoomed(m_hwnd) && !IsWindowArranged(m_hwnd);
    m_surface.CornerRadius(isRounded ? WindowRadius() : CornerRadius{});
}

void WindowFrame::UpdateShape()
{
    if (!m_shadow)
    {
        return;
    }
    if (IsIconic(m_hwnd))
    {
        m_wasMinimized = true;
        m_shadowTimer.Stop();
        m_shadow->Hide();
        return;
    }
    if (std::exchange(m_wasMinimized, false))
    {
        ShowShadowAfterAnimation();
    }
    RECT window{};
    THROW_IF_WIN32_BOOL_FALSE(GetWindowRect(m_hwnd, &window));
    const SIZE size{window.right - window.left, window.bottom - window.top};
    const bool isRounded = !IsZoomed(m_hwnd) && !IsWindowArranged(m_hwnd);
    const int radius = isRounded ? MulDiv(static_cast<int>(WindowRadius().TopLeft),
                                          static_cast<int>(GetDpiForWindow(m_hwnd)), USER_DEFAULT_SCREEN_DPI)
                                 : 0;
    if (size.cx != m_shapeSize.cx || size.cy != m_shapeSize.cy || radius != m_shapeRadius)
    {
        // Remembered first, because setting the region sends WM_WINDOWPOSCHANGED again.
        m_shapeSize = size;
        m_shapeRadius = radius;
        ClipCorners();
    }
    if (IsWindowVisible(m_hwnd) && !m_isHidden && !IsZoomed(m_hwnd) && m_shadowStrength > 0)
    {
        m_shadow->Update(radius);
    }
    else
    {
        m_shadow->Hide();
    }
}

void WindowFrame::ShowShadowAfterAnimation()
{
    ANIMATIONINFO animation{.cbSize = sizeof(animation)};
    THROW_IF_WIN32_BOOL_FALSE(SystemParametersInfoW(SPI_GETANIMATION, sizeof(animation), &animation, 0));
    m_shadowStrength = animation.iMinAnimate ? 0 : 1;
    m_shadow->SetStrength(m_shadowStrength);
    if (m_shadowStrength == 0)
    {
        m_shadowTimer.Interval(RestoreAnimation);
        m_shadowTimer.Start();
    }
}

void WindowFrame::FadeShadow()
{
    m_shadowStrength = std::min(1.0, m_shadowStrength + ShadowFadeStep);
    m_shadow->SetStrength(m_shadowStrength);
    m_shadowTimer.Interval(ShadowFadeInterval);
    if (m_shadowStrength == 1)
    {
        m_shadowTimer.Stop();
    }
    UpdateShape();
}

void WindowFrame::ClipCorners()
{
    // DWM puts a slightly tinted sheet behind transparent parts of a window. In the corners it would be
    // visible as a rectangle. The region is a little larger than the content, whose smooth edge must not be
    // cut off.
    //
    // Without rounded corners, the region is a rectangle instead of none: after a region was removed, Windows
    // 10 draws the content of a maximized window shifted by the width of the frame.
    // It covers only the client area. A maximized window is larger than the screen and would otherwise take
    // clicks on the monitor next to it.
    RECT area{};
    THROW_IF_WIN32_BOOL_FALSE(GetClientRect(m_hwnd, &area));
    RECT window{};
    THROW_IF_WIN32_BOOL_FALSE(GetWindowRect(m_hwnd, &window));
    POINT origin{};
    THROW_IF_WIN32_BOOL_FALSE(ClientToScreen(m_hwnd, &origin));
    THROW_IF_WIN32_BOOL_FALSE(OffsetRect(&area, origin.x - window.left, origin.y - window.top));

    const int diameter = 2 * (m_shapeRadius - 1);
    wil::unique_hrgn region{m_shapeRadius > 0 ? CreateRoundRectRgn(area.left, area.top, area.right + 1,
                                                                   area.bottom + 1, diameter, diameter)
                                              : CreateRectRgnIndirect(&area)};
    THROW_LAST_ERROR_IF_NULL(region);
    THROW_LAST_ERROR_IF(SetWindowRgn(m_hwnd, region.get(), TRUE) == 0);
    // From now on the region belongs to Windows.
    region.release();
}

int WindowFrame::BorderThickness() const
{
    // A maximized window cannot be resized, so its buttons reach into the corner of the screen.
    return m_presenter.State() == OverlappedPresenterState::Maximized ? 0 : ResizeBorderThickness(m_hwnd);
}

RectInt32 WindowFrame::ButtonBounds(FrameworkElement const& button) const
{
    // Button regions win over border regions. They must end at the border, or the corner could not be
    // grabbed.
    RECT client{};
    THROW_IF_WIN32_BOOL_FALSE(GetClientRect(m_hwnd, &client));
    const int border = BorderThickness();
    const RectInt32 bounds = PixelBounds(button);
    const int right = std::min<int>(bounds.X + bounds.Width, client.right - border);
    const int top = std::max<int>(bounds.Y, border);
    return {bounds.X, top, right - bounds.X, bounds.Y + bounds.Height - top};
}

void WindowFrame::UpdateRegions()
{
    RECT client{};
    THROW_IF_WIN32_BOOL_FALSE(GetClientRect(m_hwnd, &client));
    const bool isMaximized = m_presenter.State() == OverlappedPresenterState::Maximized;
    const int border = BorderThickness();
    m_nonClientInput.SetRegionRects(NonClientRegionKind::Caption, {PixelBounds(m_titleBar)});
    m_nonClientInput.SetRegionRects(NonClientRegionKind::Maximize,
                                    {ButtonBounds(m_titleBar.MaximizeButton())});
    UpdateControlRegions();

    const auto setBorder = [&](NonClientRegionKind kind, RectInt32 bounds) {
        if (isMaximized)
        {
            m_nonClientInput.ClearRegionRects(kind);
        }
        else
        {
            m_nonClientInput.SetRegionRects(kind, {bounds});
        }
    };
    setBorder(NonClientRegionKind::LeftBorder, {0, 0, border, client.bottom});
    setBorder(NonClientRegionKind::TopBorder, {0, 0, client.right, border});
    setBorder(NonClientRegionKind::RightBorder, {client.right - border, 0, border, client.bottom});
    setBorder(NonClientRegionKind::BottomBorder, {0, client.bottom - border, client.right, border});
}

void WindowFrame::UpdateControlRegions()
{
    std::vector<FrameworkElement> controls{m_titleBar.MinimizeButton(), m_titleBar.CloseButton()};
    for (const auto& content : {m_titleBar.Center(), m_titleBar.Tools()})
    {
        if (content)
        {
            CollectControls(content, controls);
        }
    }
    // Menus and panels may lie over the title bar.
    if (const auto root = m_titleBar.XamlRoot())
    {
        for (const auto& popup : Media::VisualTreeHelper::GetOpenPopupsForXamlRoot(root))
        {
            const auto content = popup.Child();
            if (content.try_as<Controls::MenuFlyoutPresenter>() ||
                content.try_as<Controls::FlyoutPresenter>())
            {
                controls.push_back(content.as<FrameworkElement>());
            }
        }
    }
    std::vector<RectInt32> usable;
    std::ranges::transform(controls, std::back_inserter(usable),
                           [&](const auto& control) { return ButtonBounds(control); });
    // Called after every layout, and most of them have nothing to do with the title bar.
    if (usable != m_usableRegions)
    {
        m_nonClientInput.SetRegionRects(NonClientRegionKind::Passthrough, usable);
        m_usableRegions = std::move(usable);
    }
}

void WindowFrame::ToggleMaximized()
{
    if (m_presenter.State() == OverlappedPresenterState::Maximized)
    {
        m_presenter.Restore();
    }
    else
    {
        m_presenter.Maximize();
    }
}

void WindowFrame::SetMaximizeButtonState(const wchar_t* state)
{
    VisualStateManager::GoToState(m_titleBar.MaximizeButton(), state, true);
}

RectInt32 WindowFrame::PixelBounds(FrameworkElement const& element) const
{
    const double scale = m_titleBar.XamlRoot().RasterizationScale();
    const auto bounds = element.TransformToVisual(nullptr).TransformBounds(
        {0, 0, static_cast<float>(element.ActualWidth()), static_cast<float>(element.ActualHeight())});
    const auto toPixels = [scale](float value) { return static_cast<int32_t>(std::lround(value * scale)); };
    return {toPixels(bounds.X), toPixels(bounds.Y), toPixels(bounds.Width), toPixels(bounds.Height)};
}

LRESULT CALLBACK WindowFrame::SubclassProcedure(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                                UINT_PTR, DWORD_PTR self) noexcept
{
    const auto frame = reinterpret_cast<WindowFrame*>(self);
    try
    {
        return frame->HandleMessage(message, wParam, lParam);
    }
    catch (...)
    {
        frame->m_errors.ReportCurrentException(ErrorContext);
        return DefSubclassProc(hwnd, message, wParam, lParam);
    }
}

LRESULT WindowFrame::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_NCCALCSIZE: {
        // Both variants of the message start with the window rectangle. Leaving it unchanged makes the client
        // area as large as the window, which removes title bar and border.
        auto& rect = *reinterpret_cast<RECT*>(lParam);
        if (IsZoomed(m_hwnd))
        {
            rect = MaximizedClientArea(rect);
        }
        return 0;
    }
    case WM_CLOSE:
        if (m_leaving)
        {
            // Asked a second time while the window is disappearing.
            return m_leaving.IsRunning() ? 0 : DefSubclassProc(m_hwnd, message, wParam, lParam);
        }
        if (m_mayClose && !m_mayClose())
        {
            return 0;
        }
        if (m_isHidden || IsIconic(m_hwnd) || !IsWindowVisible(m_hwnd) || !AnimationsEnabled())
        {
            return DefSubclassProc(m_hwnd, message, wParam, lParam);
        }
        Leave();
        return 0;

    case WM_SETTEXT:
    case WM_SETICON:
        return WithoutTitleBar(message, wParam, lParam);

    case WM_NCPAINT:
    case WM_NCUAHDRAWCAPTION:
    case WM_NCUAHDRAWFRAME:
        // The region for the corners turns off the frame of DWM, and the old one would be painted instead. It
        // is visible wherever the content is transparent, above all before its first picture.
        return m_shadow ? 0 : DefSubclassProc(m_hwnd, message, wParam, lParam);

    case WM_ERASEBKGND: {
        // The window class would paint white here, visible as a flashing strip while resizing. Black without
        // alpha is transparent for DWM.
        RECT client{};
        THROW_IF_WIN32_BOOL_FALSE(GetClientRect(m_hwnd, &client));
        FillRect(reinterpret_cast<HDC>(wParam), &client, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        return TRUE;
    }
    case WM_ENTERSIZEMOVE:
        m_isMovingOrSizing = true;
        return DefSubclassProc(m_hwnd, message, wParam, lParam);

    case WM_EXITSIZEMOVE:
        m_isMovingOrSizing = false;
        Update();
        return DefSubclassProc(m_hwnd, message, wParam, lParam);

    case WM_WINDOWPOSCHANGED: {
        const LRESULT result = DefSubclassProc(m_hwnd, message, wParam, lParam);
        UpdateShape();
        return result;
    }
    case WM_NCACTIVATE:
        if (m_shadow)
        {
            m_shadow->SetActive(wParam != FALSE);
        }
        // -1 keeps Windows from painting its own frame over the content when the focus changes.
        return DefSubclassProc(m_hwnd, message, wParam, -1);

    case WM_DESTROY: {
        const HWND hwnd = m_hwnd;
        Disconnect();
        return DefSubclassProc(hwnd, message, wParam, lParam);
    }
    default:
        return DefSubclassProc(m_hwnd, message, wParam, lParam);
    }
}

} // namespace slipway
