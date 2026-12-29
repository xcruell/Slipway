#include "pch.h"
#include "Slipway/Themes/IconProvider.h"

#include "Slipway.Core/Domain/FileAddress.h"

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

IconProvider::ImageSource IconProvider::ForSymbol(const std::wstring& symbol)
{
    const std::wstring path = PathOfSymbol(symbol);
    return path.empty() ? nullptr : Load(path);
}

IconProvider::ImageSource IconProvider::ForImage(const std::wstring& path)
{
    const auto loaded = m_loaded.find(path);
    if (loaded != m_loaded.end())
    {
        return loaded->second;
    }
    const winrt::Microsoft::UI::Xaml::Media::Imaging::BitmapImage image{
        winrt::Windows::Foundation::Uri{FileAddress(path)}};
    m_loaded.emplace(path, image);
    return image;
}

std::wstring IconProvider::PathOfSymbol(const std::wstring& symbol)
{
    return std::ranges::find(LookSymbols, symbol) == LookSymbols.end() ? std::wstring{}
                                                                       : L"fluent-color/" + symbol;
}

} // namespace slipway
