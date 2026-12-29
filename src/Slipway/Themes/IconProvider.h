#pragma once

#include <array>

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Themes/Icons.h"

namespace slipway
{

// Names of icons from Fluent Color that users can choose for things of their own. They are saved in settings.
// A program that uses them sets SlipwayLookSymbols to true in its project.
inline constexpr std::array LookSymbols{
    L"star",        L"heart",        L"home",      L"briefcase",     L"book",       L"library",
    L"document",    L"image",        L"camera",    L"video",         L"headphones", L"mic",
    L"sport",       L"trophy",       L"food",      L"gift",          L"beach",      L"animal-paw-print",
    L"people",      L"person",       L"mail",      L"chat",          L"calendar",   L"clock",
    L"code",        L"database",     L"cloud",     L"globe",         L"wrench",     L"toolbox",
    L"paint-brush", L"puzzle-piece", L"lightbulb", L"coin-multiple", L"receipt",    L"shield",
    L"lock-closed"};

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
    // One of LookSymbols, otherwise null.
    [[nodiscard]] ImageSource ForSymbol(const std::wstring& symbol);
    // Any image on the disk, by its path. The file must not change afterwards.
    [[nodiscard]] ImageSource ForImage(const std::wstring& path);

protected:
    // As in IconName. Empty if there is no such symbol, for example because the settings file is damaged.
    [[nodiscard]] static std::wstring PathOfSymbol(const std::wstring& symbol);
    // path as in IconName.
    [[nodiscard]] ImageSource Load(const std::wstring& path);

private:
    std::map<std::wstring, ImageSource, std::less<>> m_loaded;
};

} // namespace slipway
