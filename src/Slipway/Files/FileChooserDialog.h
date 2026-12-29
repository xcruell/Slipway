#pragma once

#include "Slipway/Files/FileChooser.h"

namespace slipway
{

struct FileQuestion
{
    enum class Kind
    {
        File,
        Files,
        Folder,
        Save,
    };

    Kind kind{};
    std::vector<std::wstring> endings;
    ShortcutChoice shortcuts{};
    // Only for saving.
    std::wstring name;
    std::wstring folder;
};

struct FileChooserServices
{
    UserSettings& settings;
    FileOperationService& files;
    IconProvider& icons;
    DialogQueue& dialogs;
    ErrorReporter& errors;
    FileChooser::IconOfFile iconOf;
};

// What FileChooser shows. chosen gets at least one path.
void ShowFileChooser(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner, FileQuestion question,
                     FileChooserServices services, FileChooser::PathsChosen chosen);

} // namespace slipway
