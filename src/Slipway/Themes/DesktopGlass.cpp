#include "pch.h"
#include "Slipway/Themes/DesktopGlass.h"

#include "Slipway/Composition/UiThread.h"
#include "Slipway/Themes/PictureBitmap.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Microsoft::UI::Windowing::AppWindow;

namespace
{

constexpr const wchar_t* ErrorContext = L"Glass";

Picture Tint(Picture picture, const GlassMaterial& glass)
{
    for (size_t index = 0; index < picture.pixels.size(); index += BytesPerPixel)
    {
        uint8_t* const pixel = &picture.pixels[index];
        const ColorValue color = SeeThrough(glass, {255, pixel[2], pixel[1], pixel[0]});
        pixel[0] = color.blue;
        pixel[1] = color.green;
        pixel[2] = color.red;
    }
    return picture;
}

} // namespace

DesktopGlass::DesktopGlass(AppWindow window, winrt::com_ptr<WindowBackdrop> backdrop, Canvas layer,
                           const DesktopWallpaper& wallpaper, ErrorReporter& errors)
    : m_window{std::move(window)}, m_backdrop{std::move(backdrop)}, m_layer{std::move(layer)},
      m_wallpaper{wallpaper}, m_errors{errors},
      m_contrast{winrt::Microsoft::UI::System::ThemeSettings::CreateForWindowId(m_window.Id())}
{
    ObserveWindow();
}

void DesktopGlass::Disconnect()
{
    m_loaded.revoke();
    m_scaleChanged.revoke();
    m_window.Changed(m_windowChanged);
    m_windowsSettings.AdvancedEffectsEnabledChanged(m_effectsChanged);
}

void DesktopGlass::ObserveWindow()
{
    m_windowChanged = m_window.Changed([this](auto&&, auto&& args) {
        if (args.DidPositionChange())
        {
            m_errors.Guard(ErrorContext, [&] { Arrange(); });
        }
    });
    // Arrives on another thread.
    m_effectsChanged = m_windowsSettings.AdvancedEffectsEnabledChanged(
        [weakSelf = get_weak(), dispatcher = m_layer.DispatcherQueue()](auto&&, auto&&) {
            PostToUiThread(dispatcher, [weakSelf] {
                if (const auto self = weakSelf.get())
                {
                    self->m_errors.Guard(ErrorContext, [&] { self->Refresh(); });
                }
            });
        });
    m_loaded = m_layer.Loaded(winrt::auto_revoke, [this](auto&&, auto&&) {
        m_errors.Guard(ErrorContext, [&] {
            m_scaleChanged = m_layer.XamlRoot().Changed(winrt::auto_revoke, [this](auto&&, auto&&) {
                m_errors.Guard(ErrorContext, [&] { Arrange(); });
            });
            Arrange();
        });
    });
}

void DesktopGlass::Show(const std::optional<GlassMaterial>& glass)
{
    if (glass != m_glass)
    {
        m_glass = glass;
        Paint();
    }
    Refresh();
}

void DesktopGlass::Refresh()
{
    // The contrast mode of Windows has colors of its own that must stay as they are.
    const bool isVisible = m_glass && !m_contrast.HighContrast();
    const bool canBlur = m_windowsSettings.AdvancedEffectsEnabled();
    m_backdrop->Show(isVisible && canBlur ? m_glass : std::nullopt);
    const bool showsPicture = isVisible && !canBlur;
    m_layer.Visibility(showsPicture ? Visibility::Visible : Visibility::Collapsed);
    if (showsPicture)
    {
        ReadPicture();
    }
}

void DesktopGlass::ReadPicture()
{
    m_wallpaper.Read(m_description, [weakSelf = get_weak(), dispatcher = m_layer.DispatcherQueue()](
                                        Result<DesktopWallpaper::Picture> picture) {
        PostToUiThread(dispatcher, [weakSelf, picture = std::move(picture)] {
            const auto self = weakSelf.get();
            if (!self)
            {
                return;
            }
            self->m_errors.Guard(ErrorContext, [&] {
                if (picture.HasValue())
                {
                    self->ShowPicture(picture.Value());
                }
                else
                {
                    // The glass stays as it was. The next Refresh tries it again.
                    self->m_errors.Log(ErrorContext, picture.Error().Message());
                }
            });
        });
    });
}

void DesktopGlass::ShowPicture(const DesktopWallpaper::Picture& picture)
{
    m_description = picture.description;
    m_desktops.clear();
    m_layer.Children().Clear();
    for (const BlurredDesktop& desktop : picture.desktops)
    {
        Image image;
        image.Stretch(Media::Stretch::Fill);
        m_layer.Children().Append(image);
        m_desktops.push_back({desktop, image});
    }
    Paint();
    Arrange();
}

void DesktopGlass::Paint()
{
    if (!m_glass)
    {
        return;
    }
    // Until the picture is loaded, and next to it.
    const ColorValue empty = SeeThrough(*m_glass, m_glass->tint);
    m_layer.Background(Media::SolidColorBrush{{255, empty.red, empty.green, empty.blue}});
    for (const Desktop& desktop : m_desktops)
    {
        desktop.image.Source(CreateBitmap(Tint(desktop.blurred.picture, *m_glass)));
    }
}

void DesktopGlass::Arrange() const
{
    if (!m_layer.XamlRoot())
    {
        return;
    }
    const double scale = m_layer.XamlRoot().RasterizationScale();
    // A maximized window begins a few pixels further inside. Nobody can see that in a blurred picture.
    const auto window = m_window.Position();
    for (const Desktop& desktop : m_desktops)
    {
        const ScreenArea& monitor = desktop.blurred.monitor;
        Canvas::SetLeft(desktop.image, (monitor.left - window.X) / scale);
        Canvas::SetTop(desktop.image, (monitor.top - window.Y) / scale);
        desktop.image.Width(monitor.width / scale);
        desktop.image.Height(monitor.height / scale);
    }
}

} // namespace slipway
