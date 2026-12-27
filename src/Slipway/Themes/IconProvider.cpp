#include "pch.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

IconProvider::ImageSource IconProvider::Get(IconName icon)
{
    return Load(icon.path);
}

IconProvider::ImageSource IconProvider::Flag(const Language& language)
{
    return Load(std::format(L"flags/{}", language.tag));
}

IconProvider::ImageSource IconProvider::Load(const std::wstring& path)
{
    const auto loaded = m_loaded.find(path);
    if (loaded != m_loaded.end())
    {
        return loaded->second;
    }
    const winrt::Microsoft::UI::Xaml::Media::Imaging::SvgImageSource source{
        winrt::Windows::Foundation::Uri{std::format(L"ms-appx:///icons/{}.svg", path)}};
    m_loaded.emplace(path, source);
    return source;
}

} // namespace slipway
