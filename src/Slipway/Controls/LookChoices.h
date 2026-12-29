#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway.Core/Platform/IconStore.h"
#include "Slipway/Files/FileChooser.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

// What users can give things of their own, such as folders or tabs, for a dialog. Every choice is reported at
// once.

// A row of colors, and one that the user mixes. Colors are 0xRRGGBB. usual stands for no color.
[[nodiscard]] winrt::Microsoft::UI::Xaml::UIElement CreateColorChoices(
    std::optional<uint32_t> current, winrt::Microsoft::UI::Xaml::UIElement const& usual,
    ErrorReporter& errors, std::function<void(std::optional<uint32_t>)> pick);

// See IconProvider::ForSymbol. Empty for none.
[[nodiscard]] winrt::Microsoft::UI::Xaml::UIElement CreateSymbolChoices(
    const std::wstring& current, IconProvider& icons, ErrorReporter& errors,
    std::function<void(const std::wstring&)> pick);

// Asks for an image and keeps a copy. chosen gets its name in the store, on the UI thread, and does not run
// if the user cancels.
void ChooseOwnImage(const IconStore& store, const FileChooser& chooser, ErrorReporter& errors,
                    std::function<void(Result<std::wstring>)> chosen);

// Why an image could not be kept, for the user.
[[nodiscard]] std::wstring DescribeImageError(const FileError& error, std::wstring_view programName);

} // namespace slipway
