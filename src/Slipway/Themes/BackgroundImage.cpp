#include "pch.h"
#include "Slipway/Themes/BackgroundImage.h"

#include <winrt/Windows.Graphics.Imaging.h>

#include "Slipway.Core/Domain/FileError.h"
#include "Slipway.Core/Themes/ShippedBackgrounds.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Media;

namespace
{

constexpr const wchar_t* ErrorContext = L"Background image";
// More pixels than most screens have would only cost memory.
constexpr uint32_t MostPixels = 3840;

} // namespace

BackgroundImage::BackgroundImage(UserSettings& settings, ErrorReporter& errors)
    : m_settings{settings}, m_errors{errors}
{
}

void BackgroundImage::Connect(Controls::Border const& layer, const GridCell& content)
{
    m_layer = layer;
    m_content = content;
    Arrange();
    Load();
}

const std::wstring& BackgroundImage::Path() const noexcept
{
    return m_settings.Current().backgroundImage;
}

void BackgroundImage::Path(std::wstring path)
{
    m_settings.Change([&](Settings& settings) { settings.backgroundImage = std::move(path); });
    Load();
}

ImageArea BackgroundImage::Area() const noexcept
{
    return m_settings.Current().backgroundArea;
}

void BackgroundImage::Area(ImageArea area)
{
    m_settings.Change([area](Settings& settings) { settings.backgroundArea = area; });
    Arrange();
}

double BackgroundImage::Opacity() const
{
    // The file may contain any number.
    const Settings& settings = m_settings.Current();
    return std::clamp(settings.backgroundOpacity.value_or(settings.standard.backgroundOpacity), LowestOpacity,
                      1.0);
}

void BackgroundImage::Opacity(double opacity)
{
    if (opacity != Opacity())
    {
        m_settings.Change([opacity](Settings& settings) { settings.backgroundOpacity = opacity; });
        Arrange();
    }
}

void BackgroundImage::ResetOpacity()
{
    m_settings.Change([](Settings& settings) { settings.backgroundOpacity.reset(); });
    Arrange();
}

const std::wstring& BackgroundImage::Problem() const noexcept
{
    return m_problem;
}

void BackgroundImage::Arrange() const
{
    using Controls::Grid;
    const bool fillsWindow = Area() == ImageArea::Window;
    Grid::SetRow(m_layer, fillsWindow ? 0 : m_content.row);
    Grid::SetRowSpan(m_layer, fillsWindow ? m_content.rows : 1);
    Grid::SetColumn(m_layer, fillsWindow ? 0 : m_content.column);
    Grid::SetColumnSpan(m_layer, fillsWindow ? m_content.columns : 1);
    m_layer.Margin(fillsWindow ? Thickness{} : ThemeResource<Thickness>(L"ContentMargin"));
    m_layer.CornerRadius(fillsWindow ? CornerRadius{} : ThemeResource<CornerRadius>(L"SurfaceRadius"));
    m_layer.Opacity(Opacity());
}

winrt::fire_and_forget BackgroundImage::Load()
{
    const auto self = get_strong();
    const uint64_t version = ++m_version;
    const std::wstring path = ResolveBackground(Path(), BackgroundDirectory()).wstring();
    std::wstring problem;
    ImageBrush brush{nullptr};
    try
    {
        if (!path.empty())
        {
            using namespace winrt::Windows::Storage;
            const auto file = co_await StorageFile::GetFileFromPathAsync(path);
            const auto stream = co_await file.OpenReadAsync();
            const auto decoder =
                co_await winrt::Windows::Graphics::Imaging::BitmapDecoder::CreateAsync(stream);
            const Imaging::BitmapImage image;
            if (decoder.OrientedPixelWidth() > MostPixels)
            {
                image.DecodePixelWidth(static_cast<int32_t>(MostPixels));
            }
            stream.Seek(0);
            co_await image.SetSourceAsync(stream);
            brush = ImageBrush{};
            brush.ImageSource(image);
            brush.Stretch(Stretch::UniformToFill);
        }
    }
    catch (const winrt::hresult_error& error)
    {
        // The settings show it. A message at every start would be too much for a missing decoration.
        problem = FileError::FromHresult(error.code(), path).Message();
    }
    catch (...)
    {
        m_errors.ReportCurrentException(ErrorContext);
    }
    if (version == m_version)
    {
        m_errors.Guard(ErrorContext, [&] {
            m_problem = std::move(problem);
            m_layer.Background(brush);
            m_changed();
        });
    }
}

winrt::event_token BackgroundImage::Changed(ChangedHandler const& handler)
{
    return m_changed.add(handler);
}

void BackgroundImage::Changed(winrt::event_token const& token) noexcept
{
    m_changed.remove(token);
}

} // namespace slipway
