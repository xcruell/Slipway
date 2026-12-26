#include "pch.h"
#include "Slipway/Settings/Slipway.AppearanceView.xaml.h"
#if __has_include("Slipway.AppearanceView.g.cpp")
#include "Slipway.AppearanceView.g.cpp"
#endif

#include "Slipway/Composition/UiThread.h"
#include "Slipway/Controls/ChoiceButton.h"
#include "Slipway/Controls/InstantToolTip.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/SwitchButton.h"
#include "Slipway/Controls/ValueSlider.h"
#include "Slipway.Core/Domain/FileAddress.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Themes/ShippedBackgrounds.h"
#include "Slipway/Themes/ThemeResource.h"

namespace winrt::Slipway::implementation
{

using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Media;

namespace
{

// A circle with the two colors of the style, and its name below.
UIElement CreateSwatch(const slipway::ColorStyle& style, hstring const& styleName)
{
    const auto addStop = [](GradientBrush const& brush, slipway::ColorValue color, double offset) {
        GradientStop stop;
        stop.Color({255, color.red, color.green, color.blue});
        stop.Offset(offset);
        brush.GradientStops().Append(stop);
    };
    LinearGradientBrush fill;
    fill.StartPoint({0, 0});
    fill.EndPoint({1, 1});
    addStop(fill, style.dark.accent, 0.35);
    addStop(fill, style.dark.cornerGlow, 1);

    const double size = slipway::ThemeResource<double>(L"SwatchSize");
    Shapes::Ellipse circle;
    circle.Width(size);
    circle.Height(size);
    circle.Fill(fill);

    TextBlock name;
    name.Text(styleName);
    name.HorizontalAlignment(HorizontalAlignment::Center);

    StackPanel swatch;
    swatch.Spacing(slipway::ThemeResource<double>(L"SwatchSpacing"));
    swatch.Children().Append(circle);
    swatch.Children().Append(name);
    return swatch;
}

// A small version of an image, and its name below.
UIElement CreateImageTile(const slipway::ShippedBackground& image, double scale)
{
    const double width = slipway::ThemeResource<double>(L"BackgroundTileWidth");
    Imaging::BitmapImage source;
    // Loads only as many pixels as are visible.
    source.DecodePixelWidth(static_cast<int32_t>(std::lround(width * scale)));
    source.UriSource(Windows::Foundation::Uri{slipway::FileAddress(image.path.wstring())});
    ImageBrush picture;
    picture.ImageSource(source);
    picture.Stretch(Stretch::UniformToFill);
    Border frame;
    frame.Width(width);
    frame.Height(slipway::ThemeResource<double>(L"BackgroundTileHeight"));
    frame.CornerRadius(slipway::ThemeResource<CornerRadius>(L"ControlRadius"));
    frame.Background(picture);

    TextBlock name;
    name.Text(image.name);
    name.HorizontalAlignment(HorizontalAlignment::Center);

    StackPanel tile;
    tile.Spacing(slipway::ThemeResource<double>(L"SwatchSpacing"));
    tile.Children().Append(frame);
    tile.Children().Append(name);
    return tile;
}

} // namespace

AppearanceView::AppearanceView(slipway::ThemeService& themes, com_ptr<slipway::BackgroundImage> background,
                               const slipway::FileChooser& chooser, std::function<void()> openColorSettings,
                               slipway::CollapsibleSections& sections, slipway::IconProvider& icons,
                               slipway::ErrorReporter& errors)
    : m_themes{themes}, m_background{std::move(background)}, m_chooser{chooser},
      m_openColorSettings{std::move(openColorSettings)}, m_sections{sections}, m_icons{icons},
      m_errors{errors}
{
}

AppearanceView::~AppearanceView()
{
    m_background->Changed(m_backgroundChanged);
}

void AppearanceView::InitializeComponent()
{
    AppearanceViewT::InitializeComponent();
    const slipway::Texts& texts = slipway::CurrentTexts();
    ConnectThemes();
    m_sections.Connect(StyleHeading(), texts.colorStyle(), L"settings.colorStyle", StyleContent());
    m_sections.Connect(ModeHeading(), texts.mode(), L"settings.mode", AppearanceChoices());
    RandomStyleHost().Child(
        slipway::CreateSwitchButton(texts.randomStyle(), m_themes.IsStyleRandom(), m_errors,
                                    [&themes = m_themes](bool isOn) { themes.IsStyleRandom(isOn); }));
    for (const slipway::ColorStyle& style : slipway::ColorStyles())
    {
        AddStyle(style, hstring{style.name});
    }
    AddStyle(m_themes.CustomStyle(), texts.customStyle());
    ConnectCustomColors();
    for (const auto& [appearance, name] : {std::pair{slipway::Appearance::System, L"Windows"},
                                           std::pair{slipway::Appearance::Light, texts.light()},
                                           std::pair{slipway::Appearance::Dark, texts.dark()}})
    {
        AppearanceChoices().Children().Append(slipway::CreateChoiceButton(
            name, box_value(name), appearance == m_themes.CurrentAppearance(), m_errors,
            [&themes = m_themes, appearance] { themes.Choose(appearance); }));
    }
    ConnectImage();
}

void AppearanceView::ConnectThemes()
{
    const slipway::Texts& texts = slipway::CurrentTexts();
    m_sections.Connect(ThemeHeading(), texts.theme(), L"settings.theme", ThemeContent());
    for (const slipway::WindowTheme& theme : slipway::WindowThemes())
    {
        const hstring name{(slipway::CurrentTexts().*theme.name)()};
        ThemeChoices().Children().Append(slipway::CreateChoiceButton(
            name, box_value(name), &theme == &m_themes.Theme(), m_errors, [weakSelf = get_weak(), &theme] {
                if (const auto self = weakSelf.get())
                {
                    self->m_themes.Choose(theme);
                    self->ShowCustomColors();
                    self->ShowGlassOptions();
                }
            }));
    }
    ConnectGlassHint();
    AddGlassSliders();
    ShowGlassOptions();
}

void AppearanceView::ConnectGlassHint()
{
    const hstring hint{slipway::CurrentTexts().glassHint()};
    GlassHintIcon().Source(m_icons.Get(slipway::Icon::Warning));
    Automation::AutomationProperties::SetName(GlassHintButton(), hint);
    TextBlock text;
    text.Text(hint);
    text.TextWrapping(TextWrapping::Wrap);
    ToolTip toolTip;
    toolTip.Content(text);
    ToolTipService::SetToolTip(GlassHintButton(), toolTip);
    slipway::ShowInstantly(toolTip, GlassHintButton(), m_errors);
    GlassHintButton().Click(
        Guarded([](AppearanceView& self, auto&&, auto&&) { self.m_openColorSettings(); }));
}

void AppearanceView::AddGlassSliders()
{
    const slipway::Texts& texts = slipway::CurrentTexts();
    const auto add = [this](const wchar_t* name, double minimum, double maximum,
                            double slipway::GlassLook::* value,
                            void (slipway::ThemeService::*change)(std::optional<double>)) {
        const auto write = [weakSelf = get_weak(), change](std::optional<double> chosen) {
            if (const auto self = weakSelf.get())
            {
                (self->m_themes.*change)(chosen);
                self->ShowCustomColors();
            }
        };
        const slipway::ValueSlider slider{
            {.name = name,
             .unit = L"%",
             .factor = 100,
             .minimum = minimum,
             .maximum = maximum,
             .step = slipway::ThemeResource<double>(L"SizeSliderStep"),
             .read = [&themes = m_themes, value] { return themes.Glass().*value; },
             .write = write,
             .reset = [write] { write(std::nullopt); }},
            m_errors};
        GlassOptions().Children().Append(slider.Element());
    };
    using slipway::GlassLook;
    using slipway::ThemeService;
    add(texts.glassClarity(), slipway::GlassLook::LowestClarity, slipway::GlassLook::HighestClarity,
        &slipway::GlassLook::clarity, &slipway::ThemeService::GlassClarity);
    add(texts.glassBlur(), slipway::GlassLook::LowestBlur, slipway::GlassLook::HighestBlur,
        &slipway::GlassLook::blur, &slipway::ThemeService::GlassBlur);
    slipway::AddHint(GlassOptions(), texts.clearGlassHint());
}

void AppearanceView::ShowGlassOptions()
{
    const auto visibility = m_themes.Theme().isClear ? Visibility::Visible : Visibility::Collapsed;
    GlassHintButton().Visibility(visibility);
    GlassOptions().Visibility(visibility);
}

void AppearanceView::AddStyle(const slipway::ColorStyle& style, hstring const& name)
{
    StyleChoices().Children().Append(slipway::CreateChoiceButton(name, CreateSwatch(style, name),
                                                                 &style == &m_themes.Style(), m_errors,
                                                                 [weakSelf = get_weak(), &style] {
                                                                     if (const auto self = weakSelf.get())
                                                                     {
                                                                         self->m_themes.Choose(style);
                                                                         self->ShowCustomColors();
                                                                     }
                                                                 }));
}

void AppearanceView::ConnectCustomColors()
{
    const slipway::Texts& texts = slipway::CurrentTexts();
    CustomColorsHint().Text(texts.customColorsHint());
    ContrastWarningText().Text(texts.lowContrast());
    ResetColorsButton().Content(box_value(hstring{texts.resetColors()}));
    using slipway::CustomColors;
    const auto add = [this](const wchar_t* name, uint32_t slipway::CustomColors::* color) {
        AddColorButton(
            name, [color](const slipway::CustomColors& colors) { return colors.*color; },
            [color](slipway::CustomColors& colors, uint32_t picked) { colors.*color = picked; });
    };
    add(texts.primaryColor(), &slipway::CustomColors::primary);
    AddColorButton(
        texts.secondAccentColor(),
        [](const slipway::CustomColors& colors) { return colors.second.value_or(colors.primary); },
        [](slipway::CustomColors& colors, uint32_t picked) { colors.second = picked; });
    add(texts.secondaryColor(), &slipway::CustomColors::background);
    add(texts.textColor(), &slipway::CustomColors::text);
    add(texts.subtextColor(), &slipway::CustomColors::subtext);
    ResetColorsButton().Click(Guarded([](AppearanceView& self, auto&&, auto&&) {
        self.m_themes.PickColors(self.IsDark(), slipway::StandardCustomColors(self.IsDark()));
        self.ShowCustomColors();
    }));
    ActualThemeChanged(Guarded([](AppearanceView& self, auto&&, auto&&) { self.ShowCustomColors(); }));
    Loaded(Guarded([](AppearanceView& self, auto&&, auto&&) { self.ShowCustomColors(); }));
}

void AppearanceView::AddColorButton(const wchar_t* name,
                                    std::function<uint32_t(const slipway::CustomColors&)> read,
                                    std::function<void(slipway::CustomColors&, uint32_t)> write)
{
    slipway::ColorButton button{
        name, m_errors, [weakSelf = get_weak(), write = std::move(write)](uint32_t picked) {
            if (const auto self = weakSelf.get())
            {
                slipway::CustomColors colors = self->m_themes.PickedColors(self->IsDark());
                write(colors, picked);
                self->m_themes.PickColors(self->IsDark(), colors);
                self->ShowCustomColors();
            }
        }};
    ColorButtons().Children().Append(button.Element());
    m_colorButtons.emplace_back(std::move(read), std::move(button));
}

void AppearanceView::ShowCustomColors()
{
    const bool isCustom = &m_themes.Style() == &m_themes.CustomStyle();
    CustomColorsPanel().Visibility(isCustom ? Visibility::Visible : Visibility::Collapsed);
    const slipway::CustomColors colors = m_themes.PickedColors(IsDark());
    for (const auto& [read, button] : m_colorButtons)
    {
        button.Show(read(colors));
    }
    // Glass that is clearer than the standard has a hint of its own.
    slipway::GlassLook look = m_themes.Glass();
    look.clarity = std::min(look.clarity, slipway::GlassLook{}.clarity);
    const slipway::WindowTheme theme = slipway::Adjust(m_themes.Theme(), look);
    const auto themed = slipway::ApplyTheme(theme, slipway::CreatePalette(colors), IsDark());
    const bool isReadable =
        std::ranges::all_of(slipway::TextBackgrounds(theme, themed), [&](slipway::ColorValue background) {
            return slipway::Contrast(themed.colors.textPrimary, background) >= slipway::TextContrast &&
                   slipway::Contrast(themed.colors.textSecondary, background) >= slipway::TextContrast;
        });
    ContrastWarning().Visibility(isReadable ? Visibility::Collapsed : Visibility::Visible);
}

void AppearanceView::ConnectImage()
{
    const slipway::Texts& texts = slipway::CurrentTexts();
    m_sections.Connect(ImageHeading(), texts.backgroundImage(), L"settings.image", ImageContent());
    // They need the scale of the screen, which is unknown until then.
    ShippedImages().Loaded(Guarded([](AppearanceView& self, auto&&, auto&&) { self.AddShippedImages(); }));
    ChooseImageButton().Content(box_value(hstring{texts.chooseImage()}));
    RemoveImageButton().Content(box_value(hstring{texts.removeImage()}));
    ChooseImageButton().Click(Guarded([](AppearanceView& self, auto&&, auto&&) {
        self.m_chooser.Choose(slipway::ChoiceKind::Image, [background = make_weak(self.m_background),
                                                           dispatcher = self.DispatcherQueue(),
                                                           &errors = self.m_errors](std::wstring path) {
            slipway::PostToUiThread(dispatcher, [background, &errors, path = std::move(path)] {
                if (const auto target = background.get())
                {
                    errors.Guard(L"Background image", [&] { target->Path(path); });
                }
            });
        });
    }));
    RemoveImageButton().Click(
        Guarded([](AppearanceView& self, auto&&, auto&&) { self.m_background->Path({}); }));

    constexpr double Percent = 100;
    const slipway::ValueSlider opacity{
        {.name = texts.imageOpacity(),
         .unit = L"%",
         .factor = Percent,
         .minimum = slipway::BackgroundImage::LowestOpacity,
         .maximum = 1,
         .step = slipway::ThemeResource<double>(L"SizeSliderStep"),
         .read = [background = m_background] { return background->Opacity(); },
         .write = [background = m_background](double value) { background->Opacity(value); },
         .reset = [background = m_background] { background->ResetOpacity(); }},
        m_errors};
    ImageOptions().Children().Append(opacity.Element());
    std::vector<slipway::SettingChoice> areas;
    for (const auto& [area, name] : {std::pair{slipway::ImageArea::Window, texts.wholeWindow()},
                                     std::pair{slipway::ImageArea::Content, texts.onlyContent()}})
    {
        areas.push_back({name, m_background->Area() == area,
                         [background = m_background, area] { background->Area(area); }});
    }
    slipway::AddChoices(ImageOptions(), texts.imageArea(), std::move(areas), m_errors);
    m_backgroundChanged = m_background->Changed([weakSelf = get_weak()] {
        if (const auto self = weakSelf.get())
        {
            self->m_errors.Guard(L"Background image", [&] { self->ShowImage(); });
        }
    });
    ShowImage();
}

void AppearanceView::AddShippedImages()
{
    if (ShippedImages().Children().Size() > 0)
    {
        return;
    }
    const double scale = XamlRoot().RasterizationScale();
    for (const slipway::ShippedBackground& image :
         slipway::FindShippedBackgrounds(slipway::BackgroundDirectory()))
    {
        const auto button = slipway::CreateChoiceButton(
            hstring{image.name}, CreateImageTile(image, scale), image.setting == m_background->Path(),
            m_errors, [background = m_background, setting = image.setting] { background->Path(setting); });
        button.Width(std::numeric_limits<double>::quiet_NaN());
        button.Tag(box_value(image.setting));
        ShippedImages().Children().Append(button);
    }
}

void AppearanceView::ShowImage()
{
    for (const auto& child : ShippedImages().Children())
    {
        const auto button = child.as<RadioButton>();
        button.IsChecked(unbox_value<hstring>(button.Tag()) == m_background->Path());
    }
    const std::wstring& setting = m_background->Path();
    const std::wstring path = slipway::ResolveBackground(setting, slipway::BackgroundDirectory()).wstring();
    const bool isShipped = path != setting;
    const std::wstring& problem = m_background->Problem();
    ImageText().Text(path.empty()      ? std::wstring{slipway::CurrentTexts().noImage()}
                     : problem.empty() ? (isShipped ? std::filesystem::path{path}.stem().wstring() : path)
                                       : path + L"\n" + problem);
    const auto visibility = path.empty() ? Visibility::Collapsed : Visibility::Visible;
    RemoveImageButton().Visibility(visibility);
    ImageOptions().Visibility(visibility);
}

bool AppearanceView::IsDark()
{
    return ActualTheme() == ElementTheme::Dark;
}

} // namespace winrt::Slipway::implementation
