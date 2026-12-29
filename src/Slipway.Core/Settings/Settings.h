#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Slipway.Core/Domain/SavedWindow.h"
#include "Slipway.Core/Platform/Json.h"
#include "Slipway.Core/Settings/CustomShortcut.h"
#include "Slipway.Core/Themes/CustomColors.h"
#include "Slipway.Core/Themes/WindowThemes.h"

namespace slipway
{

enum class Appearance
{
    // Like Windows.
    System,
    Light,
    Dark,
};

// Where the background image is visible.
enum class ImageArea
{
    Window,
    // Only behind the files and pages, not behind the sidebar and the header.
    Content,
};

// What applies as long as the user has chosen nothing else. A program can have its own.
struct StandardSettings
{
    double scrollSpeed{1};
    double backgroundOpacity{0.25};
    GlassLook glass;
};

// The settings that every program has. It keeps its own ones besides.
struct Settings
{
    // For example "de-DE". Empty: like Windows.
    std::wstring language;
    // Empty: the standard style.
    std::wstring colorStyle;
    // Empty: the standard theme.
    std::wstring theme;
    // Every start takes another style, which then replaces colorStyle.
    bool usesRandomColorStyle{};
    Appearance appearance{Appearance::System};
    // Whether a process waits for the next start while no window is open. See StandbyProcess.
    bool staysReady{};
    // How fast the mouse wheel scrolls, 1 is normal. Empty: the standard speed.
    std::optional<double> scrollSpeed;
    // Ids of the sections of which only the heading is shown.
    std::vector<std::wstring> collapsedSections;
    // Ids of the opened ones among those that are closed at first.
    std::vector<std::wstring> expandedSections;
    // Empty: never changed.
    std::optional<CustomColors> customDarkColors;
    std::optional<CustomColors> customLightColors;
    // The path of an image behind everything. Empty: none.
    std::wstring backgroundImage;
    ImageArea backgroundArea{ImageArea::Window};
    // From 0 for invisible to 1. Empty: the standard.
    std::optional<double> backgroundOpacity;
    // How clear and how blurred glass is, compared to the standard. Empty: the standard.
    std::optional<double> glassClarity;
    std::optional<double> glassBlur;
    // The part of the space that the left half of a split view gets. Empty: one half.
    std::optional<double> splitShare;
    // Where the window was closed last. Empty: Windows chooses.
    std::optional<SavedWindow> window;
    // Only those that the user has changed.
    std::vector<CustomShortcut> shortcuts;
    // Paths, the newest first.
    std::vector<std::wstring> recentFiles;
    // Where the user chose a file last. Empty: nowhere yet.
    std::wstring chooserFolder;
    // The last version that has told what is new. Empty: none so far.
    std::wstring seenVersion;
    // Whether there was no file with settings yet. Never saved.
    bool isFirstStart{};
    // Never saved either.
    StandardSettings standard;
};

// Entries that are missing or damaged leave the standard.
void ReadSettings(ABI::Windows::Data::Json::IJsonObject* object, Settings& settings);
void WriteSettings(ABI::Windows::Data::Json::IJsonObject* object, const Settings& settings);
// Of the entries that WriteSettings leaves out while they are at their standard.
[[nodiscard]] std::vector<const wchar_t*> OptionalSettingNames();

} // namespace slipway
