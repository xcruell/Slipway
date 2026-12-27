#pragma once

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Themes/Icons.h"

namespace slipway
{

// Loads every icon once and shares it between all places that show it. Use it only on the UI thread.
class IconProvider
{
public:
    using ImageSource = winrt::Microsoft::UI::Xaml::Media::ImageSource;

    IconProvider() = default;
    IconProvider(const IconProvider&) = delete;
    IconProvider& operator=(const IconProvider&) = delete;

    [[nodiscard]] ImageSource Get(IconName icon);
    [[nodiscard]] ImageSource Flag(const Language& language);

protected:
    // path as in IconName.
    [[nodiscard]] ImageSource Load(const std::wstring& path);

private:
    std::map<std::wstring, ImageSource, std::less<>> m_loaded;
};

} // namespace slipway
