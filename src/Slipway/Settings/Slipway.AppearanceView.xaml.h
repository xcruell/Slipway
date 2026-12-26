#pragma once

#include "Slipway.AppearanceView.g.h"

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Controls/CollapsibleSections.h"
#include "Slipway/Controls/ColorButton.h"
#include "Slipway.Core/Shell/FileChooser.h"
#include "Slipway/Themes/BackgroundImage.h"
#include "Slipway/Themes/IconProvider.h"
#include "Slipway/Themes/ThemeService.h"

namespace winrt::Slipway::implementation
{

struct AppearanceView : AppearanceViewT<AppearanceView>
{
    // openColorSettings shows the page of the Windows settings with the transparency effects.
    AppearanceView(slipway::ThemeService& themes, com_ptr<slipway::BackgroundImage> background,
                   const slipway::FileChooser& chooser, std::function<void()> openColorSettings,
                   slipway::CollapsibleSections& sections, slipway::IconProvider& icons,
                   slipway::ErrorReporter& errors);
    ~AppearanceView();

    void InitializeComponent();

private:
    void AddStyle(const slipway::ColorStyle& style, hstring const& name);
    void ConnectThemes();
    // Glass is only blurred if Windows is set up for it.
    void ConnectGlassHint();
    void AddGlassSliders();
    void ShowGlassOptions();
    void ConnectCustomColors();
    void AddColorButton(const wchar_t* name, std::function<uint32_t(const slipway::CustomColors&)> read,
                        std::function<void(slipway::CustomColors&, uint32_t)> write);
    void ConnectImage();
    void AddShippedImages();
    void ShowImage();
    void ShowCustomColors();
    // Whether the page is dark at the moment, by choice or because Windows is.
    [[nodiscard]] bool IsDark();

    std::vector<std::pair<std::function<uint32_t(const slipway::CustomColors&)>, slipway::ColorButton>>
        m_colorButtons;

    template <typename Function> auto Guarded(Function function)
    {
        return m_errors.Handler(get_weak(), L"Colors", std::move(function));
    }

    slipway::ThemeService& m_themes;
    com_ptr<slipway::BackgroundImage> m_background;
    const slipway::FileChooser& m_chooser;
    std::function<void()> m_openColorSettings;
    slipway::CollapsibleSections& m_sections;
    slipway::IconProvider& m_icons;
    slipway::ErrorReporter& m_errors;
    event_token m_backgroundChanged;
};

} // namespace winrt::Slipway::implementation
