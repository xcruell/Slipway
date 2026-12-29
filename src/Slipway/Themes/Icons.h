#pragma once

namespace slipway
{

// An icon that the program brings along: its path below the folder "icons", without the ending.
struct IconName
{
    const wchar_t* path;
};

// The icons that Slipway and most programs need. A program can add a namespace with its own ones.
namespace Icon
{

inline constexpr IconName Slipway{L"app/slipway"};
inline constexpr IconName Refresh{L"custom/refresh"};
inline constexpr IconName Cut{L"custom/cut"};
inline constexpr IconName Copy{L"custom/copy"};
inline constexpr IconName Paste{L"custom/paste"};
inline constexpr IconName Delete{L"custom/delete"};
inline constexpr IconName Undo{L"custom/undo"};
inline constexpr IconName NewTab{L"fluent-color/add-circle"};
inline constexpr IconName CloseTab{L"fluent-color/dismiss-circle"};
inline constexpr IconName Open{L"custom/open"};
inline constexpr IconName Link{L"fluent-color/link"};
inline constexpr IconName Properties{L"custom/info"};
inline constexpr IconName More{L"custom/more"};
inline constexpr IconName Settings{L"fluent-color/settings"};
inline constexpr IconName Folder{L"custom/folder"};
inline constexpr IconName Up{L"custom/arrow-up"};
inline constexpr IconName NewFolder{L"custom/folder-add"};
inline constexpr IconName Home{L"fluent-color/home"};
inline constexpr IconName Desktop{L"fluent-color/laptop"};
inline constexpr IconName Documents{L"fluent-color/document-text"};
inline constexpr IconName Downloads{L"custom/download"};
inline constexpr IconName Music{L"custom/music"};
inline constexpr IconName Videos{L"fluent-color/video"};
inline constexpr IconName LocalDrive{L"custom/hard-drive"};
inline constexpr IconName NetworkDrive{L"custom/network-drive"};
inline constexpr IconName Pictures{L"fluent-color/image"};
inline constexpr IconName File{L"fluent-color/document"};
inline constexpr IconName Recent{L"fluent-color/history"};
inline constexpr IconName Add{L"fluent-color/add-circle"};
inline constexpr IconName Warning{L"fluent-color/warning"};
inline constexpr IconName Look{L"fluent-color/paint-brush"};
inline constexpr IconName Edit{L"fluent-color/edit"};
inline constexpr IconName Save{L"fluent-color/checkmark-circle"};
inline constexpr IconName Discard{L"fluent-color/dismiss-circle"};
inline constexpr IconName Files{L"fluent-color/document-folder"};
inline constexpr IconName Mouse{L"fluent-color/options"};
inline constexpr IconName Keyboard{L"fluent-color/apps-list"};
inline constexpr IconName Language{L"fluent-color/chat-multiple"};
inline constexpr IconName Update{L"fluent-color/arrow-sync"};

} // namespace Icon

} // namespace slipway
