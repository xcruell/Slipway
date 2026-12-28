# Parts

What is where. Look here before writing something new, and add new parts.

`Slipway.Core` knows nothing about the user interface. `Slipway` is the user interface and uses `Slipway.Core`. Neither knows the programs that use them.

## Slipway.Core

| File | Purpose |
|---|---|
| `Domain/Result`, `Domain/FileError` | A return value with an expected error. `FileError` is the only place that translates the error codes of Windows. |
| `Domain/FolderPath` | The checked, complete path of a folder. |
| `Domain/FileName`, `Domain/FileAddress`, `Domain/FileSize` | Rules for file names, files as an address for WinUI, sizes as text. |
| `Domain/SavedWindow`, `Domain/ScreenArea` | Where a window was, and how it fits on the screens that exist now. |
| `Domain/TextSearch` | How well a text fits to what the user types. |
| `Domain/TabList` | Tabs in their order, and which one is active. |
| `Domain/RecentPaths` | A short list of paths with the newest first. |
| `Domain/VersionNumber` | Reads and compares version numbers. |
| `Domain/NewFileType`, `Domain/Picture` | Plain data: a kind of file that can be created, and the pixels of an image. |
| `Language/Texts` | All texts of Slipway in one structure, with one file for each language. |
| `Language/Phrase` | A text with gaps. The build fails if a translation lacks a text or a gap. |
| `Language/Language` | The languages, the choice between them, and `CurrentTexts()`. |
| `Operations/FileOperationService` | The only place that changes files as a whole: copy, move, rename, recycle, create, undo. `RecycleNow` does it on the thread of the caller. |
| `Operations/OperationRecorder` | What Windows really did during an operation. Prevents deleting for good without a question. |
| `Operations/OperationControl`, `Operations/ProgressRelay` | Following, holding and cancelling an operation, and the question about names that are in use. |
| `Operations/SafeFileWriter` | Writes the content of a file so that there is always a complete one: a temporary file, read again and compared, then `ReplaceFileW`. Refuses to replace a state that the caller does not know. |
| `Operations/TransferPlan` | What copying or moving would do, found out before anything changes. |
| `Platform/ProgramFolders` | `ProgramIdentity`, and the folders of a program. |
| `Platform/SlipwayVersion` | The version of Slipway, shown in the settings of every program. |
| `Platform/PlatformCapabilities` | The only place that asks for the version of Windows. |
| `Platform/Logger` | The log, one file for each day. |
| `Platform/FileStamp` | The state of a file, by size and time. |
| `Platform/SingleInstance` | One running instance of a program. Later starts hand over their files. |
| `Platform/ShellThread` | A thread for calls to the Windows shell. |
| `Platform/HttpsRequest` | The only place with internet access. |
| `Platform/Sha256` | Checksums. |
| `Platform/ProgramRegistration` | The entry of Windows that lets other programs find this one. Only if the user wants it. |
| `Platform/ProgramStart`, `Platform/EmbeddedProgram` | Starting programs, and unpacking or updating the one inside a single `.exe`. |
| `Platform/FileVersion` | The version of a program file. |
| `Platform/ImageFile`, `Platform/LocalContent` | Reading images, and whether a file is on this computer or only in the cloud. |
| `Platform/Json`, `Platform/Utf8`, `Platform/MouseSettings` | JSON, text encoding, the mouse wheel settings of Windows. |
| `Settings/Settings` | The settings that every program has. |
| `Settings/CustomShortcut` | A changed shortcut, and which keys can be one. |
| `Settings/SettingsFile` | The JSON file. Several windows can use it at the same time. |
| `Shell/FileChooser`, `Shell/ShellItems` | The Windows dialogs for files and folders, and paths as objects of the shell. |
| `Themes/ColorStyles`, `Themes/WindowThemes`, `Themes/CustomColors` | The values of all color styles and themes. Data only. |
| `Themes/GlassMaterial` | How glass changes the colors behind it. |
| `Themes/DesktopWallpaper`, `Themes/ShippedBackgrounds` | The desktop background, blurred, and the images in `assets/backgrounds`. |
| `Updates/UpdateService`, `Updates/Release`, `Updates/CheckedFile` | Finding and downloading the newest version from GitHub, and checking it. |
| `Updates/UpdateInstaller`, `Updates/StartOptions` | Replacing the files of the program. |
| `Updates/OldVersions` | What single programs up to Slipway 0.2.0 have left behind. |

`tests/Slipway.Core.Tests` tests this part. The older parts are still tested in Skerry.

## Slipway.Launcher

The small program that a user starts. It lies next to the folder `app` and starts the real program in there. As a single `.exe` it contains that folder, and unpacks it to `%LOCALAPPDATA%\Programs\<name>` before the first start. A newer single `.exe` replaces the version there like any other update, an older one starts it as it is. A program only needs a project that sets `ProgramName` and imports `Slipway.Launcher.props`, like `example/Launcher`.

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
| `Commands/WindowCommands` | The commands of a window with their shortcuts and buttons. |
| `Commands/CustomShortcuts` | The shortcuts that the user has changed. |
| `Composition/ErrorReporter` | The boundary for unexpected errors: writes them to the log and shows them. |
| `Composition/RecentFiles` | The files that were opened last. |
| `Composition/UserSettings` | The settings of a running program. Saves changes together. |
| `Composition/ProgramLanguage`, `Composition/LanguageChange` | Applies the language, also while the program is running. |
| `Composition/UiThread` | Brings results from other threads to the UI thread. |
| `Window/WindowFrame`, `Window/WindowShadow` | Replaces title bar and border of Windows, but keeps moving, resizing, docking and the shadow. |
| `Window/WindowPosition` | Remembers and restores the place of the window. |
| `Controls/WindowTitleBar` | The bar at the top, with logo, name, tools and window buttons. |
| `Controls/TopicsPage` | A page with topics on the left, such as the settings. |
| `Controls/SettingsCard`, `Controls/CollapsibleSections` | Cards with a heading that closes them, and their usual content. |
| `Controls/SwitchButton`, `Controls/ChoiceButton`, `Controls/ValueSlider`, `Controls/ColorButton` | Input. `ColorFlyout` is the choice of a color without the button. |
| `Controls/Dialog` | Dialogs and forms. `DialogQueue` shows one after the other. `StartAtCloseButton` keeps a quick press of Enter from choosing something. |
| `Controls/StartPage` | What a window shows while no file is open: logo, hint, buttons and recent files. |
| `Controls/Notices` | Short messages, with an action such as undo, and running work with a bar and buttons to hold and cancel it. |
| `Controls/CommandSearch` | Finds a command by its name and runs it, usually with Ctrl+Shift+P. |
| `Controls/TabStrip` | A row of tabs, with a dot for unsaved changes. |
| `Controls/UnsavedChanges` | Asks whether to save before something closes. `WindowFrame::AskBeforeClosing` does the same for the window. |
| `Controls/CommandMenu`, `Controls/CommandButton` | Menus and icon buttons for commands. |
| `Controls/DraggableRows`, `Controls/TileReordering`, `Controls/DragPicture`, `Controls/RepeaterElements` | Arranging by mouse or keyboard. |
| `Controls/SplitPanes` | Two halves with a border that can be moved. |
| `Controls/WheelScrolling` | Even scrolling with the mouse wheel, at a speed the user can choose. |
| `Controls/InstantToolTip`, `Controls/MiddleClick`, `Controls/PageClosing`, `Controls/StyledElements` | Small helpers for elements. |
| `Settings/AppearanceView`, `Settings/CommonCards` | The settings that every program has: appearance, language, scrolling, about, updates, and whether other programs may find this one. |
| `Settings/ShortcutsCard` | Shows all shortcuts and lets the user change them. |
| `Settings/Welcome` | Language, color style and mode at the very first start. |
| `Settings/StyleChoices`, `Settings/LanguageChoices` | The tiles for color styles and modes, and the languages with their flags. |
| `Themes/All.xaml` | Merges all dictionaries. `Colors.xaml` has brushes by meaning, `Metrics.xaml` all sizes, the others the styles. |
| `Themes/ThemeService` | The only place that switches colors and themes. |
| `Themes/Icons`, `Themes/IconProvider`, `Themes/PictureBitmap` | The icons of every program, loading them, and pixels as an image for WinUI. |
| `Themes/BackgroundImage` | The background image of the window. |
| `Themes/WindowBackdrop`, `Themes/DesktopGlass`, `Themes/GlassBrush`, `Themes/GlassEffect` | Transparency and glass. |
| `Themes/ThemeResource` | Sizes and styles for code. |
| `Updates/UpdateViewModel`, `Updates/UpdateInstallation` | The steps of an update for the settings, and installing it. |
