# Parts

What is where. Look here before writing something new, and add new parts.

`Slipway.Core` knows nothing about the user interface. `Slipway` is the user interface and uses `Slipway.Core`. Neither knows the programs that use them.

## Slipway.Core

| File | Purpose |
|---|---|
| `Domain/Result`, `Domain/FileError` | A return value with an expected error. `FileError` is the only place that translates the error codes of Windows. |
| `Domain/FolderPath` | The checked, complete path of a folder. |
| `Domain/FileName`, `Domain/FileAddress`, `Domain/FileSize` | Rules for file names and for several folders in one text such as `a/b`, files as an address for WinUI, sizes as text. |
| `Domain/SavedWindow`, `Domain/ScreenArea` | Where a window was, and how it fits on the screens that exist now. |
| `Domain/TextSearch` | How well a text fits to what the user types. |
| `Domain/TabList` | Tabs in their order, and which one is active. |
| `Domain/TabGroups` | The color and icon of a tab, groups of tabs, and where a tab goes when it changes its group, and which group it belongs to after it was dragged. |
| `Domain/RecentPaths` | A short list of paths with the newest first. |
| `Domain/FileItem`, `Domain/SortOrder` | One entry of a folder, and the order of entries: folders first, numbers in natural order (2 before 10). `AfterClickOn` is what a click on a column does to it. |
| `Domain/FileTime` | A date and time in the format of the user, if needed with seconds. |
| `Domain/TypeAhead` | Finds the entry that begins with the typed letters. |
| `Domain/VersionNumber` | Reads and compares version numbers. |
| `Domain/WholeNumber` | Reads a number that the user types, and counts it up and down. |
| `Domain/MultiplyDivide` | An exact product and quotient, even if the product needs more than 64 bits. |
| `Domain/NewFileType`, `Domain/Picture` | Plain data: a kind of file that can be created, and the pixels of an image. |
| `Language/Texts` | All texts of Slipway in one structure, with one file for each language. |
| `Language/Phrase` | A text with gaps. The build fails if a translation lacks a text or a gap. |
| `Language/Language` | The languages, the choice between them, and `CurrentTexts()`. |
| `Operations/FileOperationService` | The only place that changes files as a whole: copy, move, rename, recycle, create, also several folders within each other, undo. With separate threads, deleting, creating and renaming never wait for a long copy. `RecycleNow` does it on the thread of the caller. `TidyUp` is for files of the program itself and never opens a dialog of Windows. |
| `Operations/OperationRecorder` | What Windows really did during an operation. Prevents deleting for good without a question. |
| `Operations/OperationControl`, `Operations/ProgressRelay` | Following, holding and cancelling an operation, also while it still waits for others, and the question about names that are in use. |
| `Operations/SafeFileWriter` | Writes the content of a file so that there is always a complete one: a temporary file, read again and compared, then `ReplaceFileW`. Refuses to replace a state that the caller does not know. |
| `Operations/TransferPlan` | What copying or moving would do, found out before anything changes. |
| `FileSystem/DirectoryReader` | Reads a folder, a single entry, or the shares of a server (`\\\\server`), and what the entries of a folder take up on the drive. Blocks, so never call it on the UI thread. |
| `FileSystem/DriveReader` | Lists drives and, on request, network places connected in Windows, and reads their free space. Never searches the network. |
| `FileSystem/FileChoice` | What the user can choose in a folder: the endings that fit, and the complete name when saving. |
| `Platform/ProgramFolders` | `ProgramIdentity`, and the folders of a program. |
| `Platform/KnownFolders` | The folders of Windows and of the user, such as the documents, videos or the program folder. |
| `Platform/SlipwayVersion` | The version of Slipway, shown in the settings of every program. |
| `Platform/PlatformCapabilities` | The only place that asks for the version of Windows. |
| `Platform/Logger` | The log, one file for each day. |
| `Platform/FileStamp` | The state of a file, by size and time. |
| `Platform/SingleInstance` | One running instance of a program. Later starts hand over their files. |
| `Platform/StandbyProcess` | A process that has prepared its window and waits for the next start. Ends itself if the program or the settings have changed. |
| `Platform/PerformanceCounter` | The clock of Windows for exact times. |
| `Platform/ShellThread` | A thread for calls to the Windows shell, also for later. |
| `Platform/HttpsRequest` | The only place with internet access. `HttpsRead` loads something small as a whole, up to a limit. |
| `Platform/Sha256` | Checksums. |
| `Platform/ProgramRegistration` | The entry of Windows that lets other programs find this one, only if the user wants it. Also finds the other programs. |
| `Platform/FileManager` | Opens a folder, or shows a file in its folder: in the file manager of the family if it is installed, otherwise in the one of Windows. |
| `Platform/FileTypeRegistration`, `Platform/EmptyRegistryKeys` | Lets Windows offer the program for file types, with an icon for each, and takes all of that back. Only for the current user, and never as the standard program. |
| `Platform/WindowsShell` | Asks Windows to open its own windows, such as the choice of standard programs. |
| `Platform/ProgramStart`, `Platform/EmbeddedProgram` | Starting programs, and unpacking or updating the one inside a single `.exe`. |
| `Platform/ProgramEnd` | Closes an older version so that it can be replaced: its waiting process silently, its windows like a click on their close button. |
| `Platform/FileVersion` | The version of a program file. |
| `Platform/ImageFile`, `Platform/LocalContent` | Reading images, and whether a file is on this computer or only in the cloud. |
| `Platform/IconStore`, `Platform/PngImage` | Copies of images that users choose as icons, scaled down, and pixels as PNG. |
| `Platform/Json`, `Platform/Utf8`, `Platform/MouseSettings` | JSON, text encoding, the mouse wheel settings of Windows. |
| `Settings/Settings` | The settings that every program has. |
| `Settings/CustomShortcut` | A changed shortcut, and which keys can be one. |
| `Settings/SettingsFile` | The JSON file. Several windows can use it at the same time. |
| `Shell/ShellItems`, `Shell/LinkTarget` | Paths as objects of the shell, and the file a shortcut leads to, without searching for targets that were moved. |
| `Audio/AudioOutput` | The device for sound: opening it, losing it, changing to another one, and which frame is audible at a certain time. The program only fills the buffer. |
| `Audio/Limiter` | Keeps loud passages below the maximum without distortion. |
| `Threads/CommandQueue`, `Threads/LatestValue`, `Threads/HandedOver` | Passing commands, values and whole objects to a thread that must never wait, such as the one for sound. |
| `Themes/ColorStyles`, `Themes/WindowThemes`, `Themes/CustomColors` | The values of all color styles and themes. Data only. |
| `Themes/GlassMaterial` | How glass changes the colors behind it. |
| `Themes/DesktopWallpaper`, `Themes/ShippedBackgrounds` | The desktop background, blurred, and the images in `assets/backgrounds`. |
| `Updates/UpdateService`, `Updates/Release`, `Updates/CheckedFile` | Finding and downloading the newest version from GitHub, and checking it. |
| `Updates/UpdateInstaller`, `Updates/StartOptions` | Replacing the files of the program. |
| `Updates/OldVersions` | What single programs up to Slipway 0.2.0 have left behind. |
| `Updates/ReleaseNotes` | Reads what a version has brought from `whats-new/<language>.md`, and whether the user has seen it. |

`tests/Slipway.Core.Tests` tests this part. The older parts are still tested in Skerry.

## Slipway.Launcher

The small program that a user starts. It lies next to the folder `app` and starts the real program in there. As a single `.exe` it contains that folder, and unpacks it to `%LOCALAPPDATA%\Programs\<name>` before the first start. A newer single `.exe` replaces the version there like any other update, and asks first if it has to close one of its windows. An older one starts it as it is. A program only needs a project that sets `ProgramName` and imports `Slipway.Launcher.props`, like `example/Launcher`.

## Scripts

| File | Purpose |
|---|---|
| `scripts/VisualStudio.ps1` | Finds Visual Studio and calls MSBuild. |
| `scripts/ProgramPackage.ps1` | Makes the finished package of a program: a folder, a zip file and a single `.exe`. |
| `scripts/SingleProgram.ps1` | Packs the program folder into the launcher. |
| `package.ps1` | Makes the package of the example. |

## Slipway

| File | Purpose |
|---|---|
| `Pch.h` | What the `pch.h` of a program includes. |
| `Commands/Command`, `Commands/KeyNames` | A command with name, icon, shortcut and condition. Keys as text. |
| `Commands/ClipboardText` | Puts text on the clipboard. |
| `Commands/PressedKeys` | Whether a key is held down at the moment. |
| `Commands/WindowCommands` | The commands of a window with their shortcuts and buttons. |
| `Commands/CustomShortcuts` | The shortcuts that the user has changed. |
| `Composition/ErrorReporter` | The boundary for unexpected errors: writes them to the log and shows them. |
| `Composition/RecentFiles` | The files that were opened last. |
| `Composition/UserSettings` | The settings of a running program. Saves changes together. |
| `Composition/ProgramLanguage`, `Composition/LanguageChange` | Applies the language, also while the program is running. |
| `Composition/UiThread` | Brings results from other threads to the UI thread. |
| `Composition/BackgroundWork` | Work on another thread whose result comes back to the UI thread, with a stop request and the usual reports of errors. |
| `Window/WindowFrame`, `Window/WindowShadow` | Replaces title bar and border of Windows, but keeps moving, resizing, docking and the shadow. |
| `Window/WindowPosition` | Remembers and restores the place of the window. |
| `Controls/WindowTitleBar` | The bar at the top, with logo, name, tools and window buttons. |
| `Controls/TopicsPage`, `Controls/PagePlace` | A page with topics on the left, such as the settings. The list lies on a plate that gets darker towards the top (`ListShade`). `PagePlace` remembers topic and position until the program ends. |
| `Controls/SettingsCard`, `Controls/CollapsibleSections` | Cards with a heading that closes them, and their usual content. |
| `Controls/SwitchButton`, `Controls/ChoiceButton`, `Controls/ValueSlider`, `Controls/ColorButton` | Input. `ColorFlyout` is the choice of a color without the button. The style `CheckStyle` makes a `ToggleButton` a small box with a tick, for one of many lines. |
| `Controls/NumberField` | A field for a whole number that also follows the mouse wheel and the arrow keys. |
| `Controls/Dialog` | Dialogs and forms. `DialogQueue` shows one after the other, or one in front of another (`ShowInFront`). `StartAtCloseButton` keeps a quick press of Enter from choosing something. |
| `Controls/StartPage` | What a window shows while no file is open: logo, hint, buttons and recent files. |
| `Files/FileChooser` | Asks for a file, several files, a folder, or a place to save, in the design of the program. The only way to it for programs. |
| `Files/FileChooserDialog`, `Files/SpecialFolders` | The window behind it, and the names and icons of the folders on its left. |
| `Controls/PanelFlyout` | A panel that opens above a bar of buttons, with new content each time, and the button for it. |
| `Controls/Notices` | Short messages, with an action such as undo, and running work with a bar and buttons to hold and cancel it. The cards can be folded up. |
| `Controls/CommandSearch` | Finds a command by its name and runs it, usually with Ctrl+Shift+P. |
| `Controls/TabStrip` | A row of tabs, with a dot for unsaved changes. Optionally with colors, menus, groups that can be collapsed, and tabs that can be dragged to another place. |
| `Controls/UnsavedChanges` | Asks whether to save before something closes. `WindowFrame::AskBeforeClosing` does the same for the window. |
| `Controls/CommandMenu`, `Controls/CommandButton` | Menus and icon buttons for commands. |
| `Controls/DraggableRows`, `Controls/TileReordering`, `Controls/PointerDrag`, `Controls/DragPicture`, `Controls/RepeaterElements` | Arranging by mouse or keyboard. |
| `Controls/SplitPanes`, `Controls/DraggableBorder` | Two halves, and the border between two areas that can be moved. |
| `Controls/Motion` | All movements: fading, gliding, and elements that glide to new places. Does nothing if animations are turned off in Windows. |
| `Controls/RightClick` | When a menu has to appear. More reliable than WinUI, which ignores a click if the mouse moves a little. |
| `Controls/LookChoices` | Color, symbol or own image for things of the user, in a dialog. |
| `Controls/WheelScrolling` | Even scrolling with the mouse wheel, at a speed the user can choose. |
| `Controls/InstantToolTip`, `Controls/MiddleClick`, `Controls/PageClosing`, `Controls/StyledElements` | Small helpers for elements. |
| `Settings/AppearanceView`, `Settings/CommonCards` | The settings that every program has: appearance, language, scrolling, about, updates, file types, waiting for the next start, and whether other programs may find this one. |
| `Settings/ShortcutsCard` | Shows all shortcuts and lets the user change them. |
| `Settings/Welcome` | Language, color style and mode at the very first start. |
| `Settings/WhatsNew` | Shows that list once after an update, and on request in the settings. |
| `Settings/StyleChoices`, `Settings/LanguageChoices` | The tiles for color styles and modes, and the languages with their flags. |
| `Themes/All.xaml` | Merges all dictionaries. `Colors.xaml` has brushes by meaning, `Metrics.xaml` all sizes, the others the styles. |
| `Themes/ThemeService` | The only place that switches colors and themes. Another color style fades in. |
| `Themes/Icons`, `Themes/IconProvider`, `Themes/PictureBitmap` | The icons of every program, loading them, and pixels as an image or a file in the memory as a stream for WinUI. |
| `Themes/BackgroundImage` | The background image of the window. |
| `Themes/WindowBackdrop`, `Themes/DesktopGlass`, `Themes/GlassBrush`, `Themes/GlassEffect` | Transparency and glass. |
| `Themes/ThemeResource` | Sizes and styles for code. |
| `Updates/UpdateViewModel`, `Updates/UpdateInstallation` | The steps of an update for the settings, and installing it. |
