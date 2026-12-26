#include "pch.h"
#include "Controls/Slipway.WindowTitleBar.xaml.h"
#if __has_include("Slipway.WindowTitleBar.g.cpp")
#include "Slipway.WindowTitleBar.g.cpp"
#endif

namespace winrt::Slipway::implementation
{

using namespace Microsoft::UI::Xaml;

void WindowTitleBar::InitializeComponent()
{
    WindowTitleBarT::InitializeComponent();
    Automation::AutomationProperties::SetName(MinimizeButton(), L"Minimize");
    Automation::AutomationProperties::SetName(MaximizeButton(), L"Maximize");
    Automation::AutomationProperties::SetName(CloseButton(), L"Close");
}

hstring WindowTitleBar::Title()
{
    return TitleText().Text();
}

void WindowTitleBar::Title(hstring const& value)
{
    TitleText().Text(value);
}

Media::ImageSource WindowTitleBar::Logo()
{
    return LogoImage().Source();
}

void WindowTitleBar::Logo(Media::ImageSource const& value)
{
    LogoImage().Source(value);
}

bool WindowTitleBar::IsTitleVisible()
{
    return TitlePanel().Visibility() == Visibility::Visible;
}

void WindowTitleBar::IsTitleVisible(bool value)
{
    TitlePanel().Visibility(value ? Visibility::Visible : Visibility::Collapsed);
}

double WindowTitleBar::TitleWidth()
{
    return TitleColumn().MinWidth();
}

void WindowTitleBar::TitleWidth(double value)
{
    TitleColumn().MinWidth(value);
}

FrameworkElement WindowTitleBar::Center()
{
    return CenterHost().Child().try_as<FrameworkElement>();
}

void WindowTitleBar::Center(FrameworkElement const& value)
{
    CenterHost().Child(value);
}

FrameworkElement WindowTitleBar::Tools()
{
    return ToolsHost().Child().try_as<FrameworkElement>();
}

void WindowTitleBar::Tools(FrameworkElement const& value)
{
    ToolsHost().Child(value);
}

bool WindowTitleBar::IsWindowMaximized() const noexcept
{
    return m_isWindowMaximized;
}

void WindowTitleBar::IsWindowMaximized(bool value)
{
    m_isWindowMaximized = value;
    MaximizeGlyph().Visibility(value ? Visibility::Collapsed : Visibility::Visible);
    RestoreGlyph().Visibility(value ? Visibility::Visible : Visibility::Collapsed);
    Automation::AutomationProperties::SetName(MaximizeButton(), value ? L"Restore" : L"Maximize");
}

} // namespace winrt::Slipway::implementation
