#include "Slipway.Core/Settings/Settings.h"

#include <utility>

namespace slipway
{

namespace
{

using namespace ABI::Windows::Data::Json;

constexpr const wchar_t* LanguageName = L"language";
constexpr const wchar_t* ColorStyleName = L"colorStyle";
constexpr const wchar_t* ThemeName = L"theme";
constexpr const wchar_t* AppearanceName = L"appearance";
constexpr const wchar_t* CollapsedSectionsName = L"collapsedSections";
constexpr const wchar_t* ExpandedSectionsName = L"expandedSections";
constexpr const wchar_t* CustomDarkColorsName = L"customDarkColors";
constexpr const wchar_t* CustomLightColorsName = L"customLightColors";
constexpr const wchar_t* SecondColorName = L"second";
constexpr const wchar_t* BackgroundImageName = L"backgroundImage";
constexpr const wchar_t* BackgroundAreaName = L"backgroundArea";
constexpr const wchar_t* RandomColorStyleName = L"randomColorStyle";

constexpr std::pair<std::optional<double> Settings::*, const wchar_t*> NumberNames[]{
    {&Settings::scrollSpeed, L"scrollSpeed"},   {&Settings::backgroundOpacity, L"backgroundOpacity"},
    {&Settings::glassClarity, L"glassClarity"}, {&Settings::glassBlur, L"glassBlur"},
    {&Settings::splitShare, L"splitShare"},
};
constexpr std::pair<Appearance, const wchar_t*> AppearanceNames[]{
    {Appearance::System, L"system"},
    {Appearance::Light, L"light"},
    {Appearance::Dark, L"dark"},
};
constexpr std::pair<ImageArea, const wchar_t*> ImageAreaNames[]{
    {ImageArea::Window, L"window"},
    {ImageArea::Content, L"content"},
};
constexpr std::pair<uint32_t CustomColors::*, const wchar_t*> CustomColorNames[]{
    {&CustomColors::primary, L"primary"},
    {&CustomColors::background, L"secondary"},
    {&CustomColors::text, L"text"},
    {&CustomColors::subtext, L"subtext"},
};

// Empty if one of the colors is missing.
std::optional<CustomColors> ReadColors(IJsonObject* object, const wchar_t* name)
{
    const JsonObject entry = ReadChild(object, name);
    if (!entry)
    {
        return std::nullopt;
    }
    CustomColors colors;
    for (const auto& [color, colorName] : CustomColorNames)
    {
        const auto value = ReadColor(entry.get(), colorName);
        if (!value)
        {
            return std::nullopt;
        }
        colors.*color = *value;
    }
    colors.second = ReadColor(entry.get(), SecondColorName);
    return colors;
}

void WriteColors(IJsonObject* object, const wchar_t* name, const CustomColors& colors)
{
    const JsonObject entry = CreateJsonObject();
    for (const auto& [color, colorName] : CustomColorNames)
    {
        WriteColor(entry.get(), colorName, colors.*color);
    }
    if (colors.second)
    {
        WriteColor(entry.get(), SecondColorName, *colors.second);
    }
    WriteChild(object, name, entry);
}

} // namespace

void ReadSettings(IJsonObject* object, Settings& settings)
{
    settings.language = ReadText(object, LanguageName);
    settings.colorStyle = ReadText(object, ColorStyleName);
    settings.theme = ReadText(object, ThemeName);
    settings.usesRandomColorStyle =
        ReadFlag(object, RandomColorStyleName).value_or(settings.usesRandomColorStyle);
    ReadChoice(object, AppearanceName, AppearanceNames, settings.appearance);
    for (const auto& [number, name] : NumberNames)
    {
        settings.*number = ReadNumber(object, name);
    }
    settings.collapsedSections = ReadTexts(object, CollapsedSectionsName);
    settings.expandedSections = ReadTexts(object, ExpandedSectionsName);
    settings.customDarkColors = ReadColors(object, CustomDarkColorsName);
    settings.customLightColors = ReadColors(object, CustomLightColorsName);
    settings.backgroundImage = ReadText(object, BackgroundImageName);
    ReadChoice(object, BackgroundAreaName, ImageAreaNames, settings.backgroundArea);
}

void WriteSettings(IJsonObject* object, const Settings& settings)
{
    WriteText(object, LanguageName, settings.language);
    WriteText(object, ColorStyleName, settings.colorStyle);
    WriteText(object, ThemeName, settings.theme);
    WriteFlag(object, RandomColorStyleName, settings.usesRandomColorStyle);
    WriteChoice(object, AppearanceName, AppearanceNames, settings.appearance);
    for (const auto& [number, name] : NumberNames)
    {
        if (settings.*number)
        {
            WriteNumber(object, name, *(settings.*number));
        }
    }
    WriteTexts(object, CollapsedSectionsName, settings.collapsedSections);
    WriteTexts(object, ExpandedSectionsName, settings.expandedSections);
    if (settings.customDarkColors)
    {
        WriteColors(object, CustomDarkColorsName, *settings.customDarkColors);
    }
    if (settings.customLightColors)
    {
        WriteColors(object, CustomLightColorsName, *settings.customLightColors);
    }
    WriteText(object, BackgroundImageName, settings.backgroundImage);
    WriteChoice(object, BackgroundAreaName, ImageAreaNames, settings.backgroundArea);
}

std::vector<const wchar_t*> OptionalSettingNames()
{
    std::vector<const wchar_t*> names;
    for (const auto& [number, name] : NumberNames)
    {
        names.push_back(name);
    }
    return names;
}

} // namespace slipway
