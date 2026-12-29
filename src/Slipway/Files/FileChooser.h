#pragma once

#include "Slipway.Core/Domain/FileItem.h"
#include "Slipway.Core/FileSystem/FileChoice.h"
#include "Slipway.Core/Operations/FileOperationService.h"
#include "Slipway/Composition/UserSettings.h"
#include "Slipway/Controls/Dialog.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

enum class ShortcutChoice
{
    // The user gets what the shortcut leads to.
    Target,
    // For programs that keep shortcuts, with their icon and parameters.
    Itself,
};

struct SaveSuggestion
{
    // Without an ending, the typed name gets the first one. Empty: any file.
    std::vector<std::wstring> endings;
    std::wstring name;
    // Empty: where the user was last.
    std::wstring folder;
};

// The dialog in which the user chooses a file or folder, in the design of the program. It only shows folders
// and never opens a file, except for a small picture of an image. Use it only on the UI thread.
class FileChooser
{
public:
    using ImageSource = IconProvider::ImageSource;
    using IconOfFile = std::function<ImageSource(const FileItem&)>;
    using PathChosen = std::function<void(const std::wstring& path)>;
    using PathsChosen = std::function<void(const std::vector<std::wstring>& paths)>;

    // files creates new folders. iconOf is for programs that know icons for files.
    FileChooser(UserSettings& settings, FileOperationService& files, IconProvider& icons,
                DialogQueue& dialogs, ErrorReporter& errors, IconOfFile iconOf = {});
    FileChooser(const FileChooser&) = delete;
    FileChooser& operator=(const FileChooser&) = delete;

    // The dialogs appear in the window of owner. Call it for every new window.
    void Connect(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner);

    // chosen does not run if the user cancels. If another dialog is open, it returns afterwards. Endings are
    // written like ".mid". Without any, all files are shown.
    void ChooseFile(std::vector<std::wstring> endings, PathChosen chosen,
                    ShortcutChoice shortcuts = ShortcutChoice::Target) const;
    void ChooseFiles(std::vector<std::wstring> endings, PathsChosen chosen) const;
    void ChooseFolder(PathChosen chosen) const;
    // The user has agreed if the file exists already.
    void ChooseSavePath(SaveSuggestion suggestion, PathChosen chosen) const;

private:
    [[nodiscard]] ImageSource IconOf(const FileItem& item) const;

    UserSettings& m_settings;
    FileOperationService& m_files;
    IconProvider& m_icons;
    DialogQueue& m_dialogs;
    ErrorReporter& m_errors;
    IconOfFile m_iconOf;
    winrt::weak_ref<winrt::Microsoft::UI::Xaml::FrameworkElement> m_owner;
};

} // namespace slipway
