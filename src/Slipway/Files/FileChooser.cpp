#include "pch.h"
#include "Slipway/Files/FileChooser.h"

#include "Slipway/Files/FileChooserDialog.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;

FileChooser::FileChooser(UserSettings& settings, FileOperationService& files, IconProvider& icons,
                         DialogQueue& dialogs, ErrorReporter& errors, IconOfFile iconOf)
    : m_settings{settings}, m_files{files}, m_icons{icons}, m_dialogs{dialogs}, m_errors{errors},
      m_iconOf{std::move(iconOf)}
{
    if (!m_iconOf)
    {
        m_iconOf = [this](const FileItem& item) { return IconOf(item); };
    }
}

void FileChooser::Connect(FrameworkElement const& owner)
{
    m_owner = owner;
}

FileChooser::ImageSource FileChooser::IconOf(const FileItem& item) const
{
    return m_icons.Get(item.isFolder                          ? Icon::Folder
                       : HasEnding(item.name, ImageEndings()) ? Icon::Pictures
                                                              : Icon::File);
}

void FileChooser::ChooseFile(std::vector<std::wstring> endings, PathChosen chosen,
                             ShortcutChoice shortcuts) const
{
    ShowFileChooser(m_owner.get(),
                    {.kind = FileQuestion::Kind::File, .endings = std::move(endings), .shortcuts = shortcuts},
                    {m_settings, m_files, m_icons, m_dialogs, m_errors, m_iconOf},
                    [chosen = std::move(chosen)](const auto& paths) { chosen(paths.front()); });
}

void FileChooser::ChooseFiles(std::vector<std::wstring> endings, PathsChosen chosen) const
{
    ShowFileChooser(m_owner.get(), {.kind = FileQuestion::Kind::Files, .endings = std::move(endings)},
                    {m_settings, m_files, m_icons, m_dialogs, m_errors, m_iconOf}, std::move(chosen));
}

void FileChooser::ChooseFolder(PathChosen chosen) const
{
    ShowFileChooser(m_owner.get(), {.kind = FileQuestion::Kind::Folder},
                    {m_settings, m_files, m_icons, m_dialogs, m_errors, m_iconOf},
                    [chosen = std::move(chosen)](const auto& paths) { chosen(paths.front()); });
}

void FileChooser::ChooseSavePath(SaveSuggestion suggestion, PathChosen chosen) const
{
    ShowFileChooser(m_owner.get(),
                    {.kind = FileQuestion::Kind::Save,
                     .endings = std::move(suggestion.endings),
                     .name = std::move(suggestion.name),
                     .folder = std::move(suggestion.folder)},
                    {m_settings, m_files, m_icons, m_dialogs, m_errors, m_iconOf},
                    [chosen = std::move(chosen)](const auto& paths) { chosen(paths.front()); });
}

} // namespace slipway
