#include "Slipway.Core/Settings/Settings.h"

#include <cmath>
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
constexpr const wchar_t* WindowName = L"window";
constexpr const wchar_t* MaximizedName = L"maximized";
constexpr const wchar_t* SeenVersionName = L"seenVersion";
constexpr const wchar_t* RecentFilesName = L"recentFiles";
constexpr const wchar_t* ChooserFolderName = L"chooserFolder";
constexpr const wchar_t* ShortcutsName = L"shortcuts";
constexpr const wchar_t* CommandEntryName = L"command";
constexpr const wchar_t* KeyName = L"key";
constexpr const wchar_t* ModifiersName = L"modifiers";
constexpr const wchar_t* RandomColorStyleName = L"randomColorStyle";
constexpr const wchar_t* StaysReadyName = L"staysReady";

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

constexpr std::pair<int ScreenArea::*, const wchar_t*> PlaceNames[]{
    {&ScreenArea::left, L"left"},
    {&ScreenArea::top, L"top"},
    {&ScreenArea::width, L"width"},
    {&ScreenArea::height, L"height"},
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

// Empty if it is missing or makes no sense.
std::optional<SavedWindow> ReadWindow(IJsonObject* object)
{
    const JsonObject entry = ReadChild(object, WindowName);
    if (!entry)
    {
        return std::nullopt;
    }
    SavedWindow window{.isMaximized = ReadFlag(entry.get(), MaximizedName).value_or(false)};
    for (const auto& [number, name] : PlaceNames)
    {
        // Far more than all screens together.
        constexpr double Limit = 100000;
        const auto value = ReadNumber(entry.get(), name);
        if (!value || !(std::abs(*value) <= Limit))
        {
            return std::nullopt;
        }
        window.bounds.*number = static_cast<int>(*value);
    }
    return window.bounds.width > 0 && window.bounds.height > 0 ? std::optional{window} : std::nullopt;
}

void WriteWindow(IJsonObject* object, const SavedWindow& window)
{
    const JsonObject entry = CreateJsonObject();
    for (const auto& [number, name] : PlaceNames)
    {
        WriteNumber(entry.get(), name, window.bounds.*number);
    }
    WriteFlag(entry.get(), MaximizedName, window.isMaximized);
    WriteChild(object, WindowName, entry);
}

std::vector<CustomShortcut> ReadShortcuts(IJsonObject* object)
{
    // Damaged numbers become zero, which stands for no key.
    const auto readNumber = [](IJsonObject* entry, const wchar_t* name) {
        constexpr double Limit = 0xFF;
        const double value = ReadNumber(entry, name).value_or(0);
        return value >= 0 && value <= Limit ? static_cast<uint32_t>(value) : 0U;
    };
    std::vector<CustomShortcut> shortcuts;
    for (const JsonObject& entry : ReadObjects(object, ShortcutsName))
    {
        shortcuts.push_back({ReadText(entry.get(), CommandEntryName),
                             {readNumber(entry.get(), KeyName), readNumber(entry.get(), ModifiersName)}});
    }
    return shortcuts;
}

} // namespace

void ReadSettings(IJsonObject* object, Settings& settings)
{
    settings.language = ReadText(object, LanguageName);
    settings.colorStyle = ReadText(object, ColorStyleName);
    settings.theme = ReadText(object, ThemeName);
    settings.usesRandomColorStyle =
        ReadFlag(object, RandomColorStyleName).value_or(settings.usesRandomColorStyle);
    settings.staysReady = ReadFlag(object, StaysReadyName).value_or(settings.staysReady);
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
    settings.window = ReadWindow(object);
    settings.shortcuts = ReadShortcuts(object);
    settings.recentFiles = ReadTexts(object, RecentFilesName);
    settings.chooserFolder = ReadText(object, ChooserFolderName);
    settings.seenVersion = ReadText(object, SeenVersionName);
}

void WriteSettings(IJsonObject* object, const Settings& settings)
{
    WriteText(object, LanguageName, settings.language);
    WriteText(object, ColorStyleName, settings.colorStyle);
    WriteText(object, ThemeName, settings.theme);
    WriteFlag(object, RandomColorStyleName, settings.usesRandomColorStyle);
    WriteFlag(object, StaysReadyName, settings.staysReady);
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
    if (settings.window)
    {
        WriteWindow(object, *settings.window);
    }
    WriteTexts(object, RecentFilesName, settings.recentFiles);
    WriteText(object, ChooserFolderName, settings.chooserFolder);
    WriteText(object, SeenVersionName, settings.seenVersion);
    WriteObjects(object, ShortcutsName, settings.shortcuts,
                 [](IJsonObject* entry, const CustomShortcut& shortcut) {
                     WriteText(entry, CommandEntryName, shortcut.command);
                     WriteNumber(entry, KeyName, shortcut.keys.key);
                     WriteNumber(entry, ModifiersName, shortcut.keys.modifiers);
                 });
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
