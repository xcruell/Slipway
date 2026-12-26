# Parts

What is where. Look here before writing something new, and add new parts.

`Slipway.Core` knows nothing about the user interface. `Slipway` is the user interface and uses `Slipway.Core`. Neither knows the programs that use them.

## Slipway.Core

| File | Purpose |
|---|---|
| `Domain/Result`, `Domain/FileError` | A return value with an expected error. `FileError` is the only place that translates the error codes of Windows. |
| `Domain/FolderPath` | The checked, complete path of a folder. |
| `Domain/FileName`, `Domain/FileAddress`, `Domain/FileSize` | Rules for file names, files as an address for WinUI, sizes as text. |
| `Domain/VersionNumber` | Reads and compares version numbers. |
| `Domain/NewFileType`, `Domain/Picture` | Plain data: a kind of file that can be created, and the pixels of an image. |
| `Language/Texts` | All texts of Slipway in one structure, with one file for each language. |
| `Language/Phrase` | A text with gaps. The build fails if a translation lacks a text or a gap. |
| `Language/Language` | The languages, the choice between them, and `CurrentTexts()`. |
| `Operations/FileOperationService` | The only place that changes files: copy, move, rename, recycle, create, undo. |
| `Operations/OperationRecorder` | What Windows really did during an operation. Prevents deleting for good without a question. |
| `Platform/ProgramFolders` | `ProgramIdentity`, and the folders of a program. |
| `Platform/SlipwayVersion` | The version of Slipway, shown in the settings of every program. |
| `Platform/PlatformCapabilities` | The only place that asks for the version of Windows. |
| `Platform/Logger` | The log, one file for each day. |
| `Platform/ShellThread` | A thread for calls to the Windows shell. |
| `Platform/HttpsRequest` | The only place with internet access. |
| `Platform/ProgramStart`, `Platform/EmbeddedProgram` | Starting programs, and unpacking the one inside a single `.exe`. |
| `Platform/ImageFile`, `Platform/LocalContent` | Reading images, and whether a file is on this computer or only in the cloud. |
| `Platform/Json`, `Platform/Utf8`, `Platform/MouseSettings` | JSON, text encoding, the mouse wheel settings of Windows. |
| `Settings/Settings` | The settings that every program has. |
| `Settings/SettingsFile` | The JSON file. Several windows can use it at the same time. |
| `Shell/FileChooser`, `Shell/ShellItems` | The Windows dialogs for files and folders, and paths as objects of the shell. |
| `Themes/ColorStyles`, `Themes/WindowThemes`, `Themes/CustomColors` | The values of all color styles and themes. Data only. |
| `Themes/GlassMaterial` | How glass changes the colors behind it. |
| `Themes/DesktopWallpaper`, `Themes/ShippedBackgrounds` | The desktop background, blurred, and the images in `assets/backgrounds`. |
| `Updates/UpdateService`, `Updates/Release`, `Updates/CheckedFile` | Finding and downloading the newest version from GitHub, and checking it. |
| `Updates/UpdateInstaller`, `Updates/StartOptions` | Replacing the files of the program. |

## Slipway

| File | Purpose |
|---|---|
| `Pch.h` | What the `pch.h` of a program includes. |
| `Commands/Command`, `Commands/KeyNames` | A command with name, icon, shortcut and condition. Keys as text. |
| `Composition/ErrorReporter` | The boundary for unexpected errors: writes them to the log and shows them. |
| `Composition/UserSettings` | The settings of a running program. Saves changes together. |
| `Composition/ProgramLanguage`, `Composition/LanguageChange` | Applies the language, also while the program is running. |
| `Composition/UiThread` | Brings results from other threads to the UI thread. |
| `Window/WindowFrame`, `Window/WindowShadow` | Replaces title bar and border of Windows, but keeps moving, resizing, docking and the shadow. |
| `Controls/WindowTitleBar` | The bar at the top, with logo, name, tools and window buttons. |
| `Controls/TopicsPage` | A page with topics on the left, such as the settings. |
| `Controls/SettingsCard`, `Controls/CollapsibleSections` | Cards with a heading that closes them, and their usual content. |
| `Controls/SwitchButton`, `Controls/ChoiceButton`, `Controls/ValueSlider`, `Controls/ColorButton` | Input. |
| `Controls/Dialog` | Dialogs and forms. `DialogQueue` shows one after the other. |
| `Controls/CommandMenu`, `Controls/CommandButton` | Menus and icon buttons for commands. |
| `Controls/DraggableRows`, `Controls/TileReordering`, `Controls/DragPicture`, `Controls/RepeaterElements` | Arranging by mouse or keyboard. |
| `Controls/SplitPanes` | Two halves with a border that can be moved. |
| `Controls/WheelScrolling` | Quick scrolling with the mouse wheel. |
| `Controls/InstantToolTip`, `Controls/MiddleClick`, `Controls/PageClosing`, `Controls/StyledElements` | Small helpers for elements. |
| `Settings/AppearanceView`, `Settings/CommonCards` | The settings that every program has: appearance, language, scrolling, about, updates. |
| `Themes/All.xaml` | Merges all dictionaries. `Colors.xaml` has brushes by meaning, `Metrics.xaml` all sizes, the others the styles. |
| `Themes/ThemeService` | The only place that switches colors and themes. |
| `Themes/Icons`, `Themes/IconProvider`, `Themes/PictureBitmap` | The icons of every program, loading them, and pixels as an image for WinUI. |
| `Themes/BackgroundImage` | The background image of the window. |
| `Themes/WindowBackdrop`, `Themes/DesktopGlass`, `Themes/GlassBrush`, `Themes/GlassEffect` | Transparency and glass. |
| `Themes/ThemeResource` | Sizes and styles for code. |
| `Updates/UpdateViewModel`, `Updates/UpdateInstallation` | The steps of an update for the settings, and installing it. |
