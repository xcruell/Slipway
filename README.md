<div align="center">

<img src="assets/icons/app/slipway.svg" width="112" alt="Slipway logo">

# Slipway

**Everything my Windows programs have in common, in one place.**

[![Release](https://img.shields.io/github/v/release/xcruell/Slipway?style=for-the-badge&color=3A9BF5)](https://github.com/xcruell/Slipway/releases/latest)
![Windows 10 | 11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4?style=for-the-badge)
![C++20](https://img.shields.io/badge/C%2B%2B-20-9A6BF5?style=for-the-badge)
[![License](https://img.shields.io/github/license/xcruell/Slipway?style=for-the-badge&color=F2793A)](LICENSE)

[What is in it](#what-is-in-it) · [Screenshots](#screenshots) · [Try it](#try-it) · [Use it](#use-it-in-a-program) · [All parts](docs/parts.md) · [Translations](#translations)

<img src="docs/screenshots/settings.png" width="900" alt="The settings page of the example with themes, color styles, light and dark, and background images">

</div>

A slipway is the ramp on which ships are built and launched. This one is for programs: the window, the themes, the settings page and all the other things that I did not want to write again for every new one.

These are built on it:

<table align="center">
  <tr>
    <td align="center" valign="top" width="200">
      <a href="https://github.com/xcruell/Skerry"><img src="https://raw.githubusercontent.com/xcruell/Skerry/main/assets/icons/app/skerry.svg" width="96" alt="Skerry logo"></a><br>
      <a href="https://github.com/xcruell/Skerry"><b>Skerry</b></a><br>
      File workspace<br>
      <sub>Browse, compare, clean up and rename, with a start page of your own</sub>
    </td>
    <td align="center" valign="top" width="200">
      <a href="https://github.com/xcruell/Calloo"><img src="https://raw.githubusercontent.com/xcruell/Calloo/main/assets/icons/app/calloo.svg" width="96" alt="Calloo logo"></a><br>
      <a href="https://github.com/xcruell/Calloo"><b>Calloo</b></a><br>
      MIDI studio for the piano<br>
      <sub>Watch the notes fall, practice along and edit them</sub>
    </td>
    <td align="center" valign="top" width="200">
      <a href="https://github.com/xcruell/Tystie"><img src="https://raw.githubusercontent.com/xcruell/Tystie/main/assets/icons/app/tystie.svg" width="96" alt="Tystie logo"></a><br>
      <a href="https://github.com/xcruell/Tystie"><b>Tystie</b></a><br>
      Text and code editor<br>
      <sub>Markdown, live logs and comparing. Unsaved text survives a crash</sub>
    </td>
    <td align="center" valign="top" width="200">
      <a href="https://github.com/xcruell/Mirrie"><img src="https://raw.githubusercontent.com/xcruell/Mirrie/main/assets/icons/app/mirrie.svg" width="96" alt="Mirrie logo"></a><br>
      <a href="https://github.com/xcruell/Mirrie"><b>Mirrie</b></a><br>
      Music visualizer and player<br>
      <sub>Draws pictures that know when the drop comes, and records them as video</sub>
    </td>
  </tr>
</table>

> [!NOTE]
> Slipway is C++20 with WinUI 3 and gets compiled into each program, so there is no extra DLL. It changes whenever one of my programs needs it to. If you use it, stay on a commit that works for you.

## What is in it

### Window and looks

- A window without the title bar and border of Windows. Moving, resizing, docking and the shadow still work as usual
- Six color styles in light and dark, one with your own colors, and a glass theme
- Twelve background images and more than two hundred color icons in one style

### Controls

- Tabs that can be put into colored groups, a split view, cards that fold, and a start page with the recent files
- A chooser for files and folders that looks like the program, not like Windows
- Dialogs, menus, switches, sliders, a color picker, and lists that can be rearranged
- Notices with an undo button, and progress that can be cancelled
- A search for commands with Ctrl+Shift+P
- Even scrolling, at a speed the user can choose
- Soft movements for windows, pages and tabs that respect the setting of Windows

### Behind the scenes

- A finished settings page for looks, language, shortcuts, scrolling and updates, and a welcome at the very first start
- 22 languages that switch at once
- Reading and sorting folders, and file operations with undo. Deleted files go to the recycle bin
- The question whether to save before something closes
- Entries in Windows for file types, with icons, that are removed without a trace
- A program that can wait in the background and then opens almost at once
- Sound output that survives unplugged headphones, with a limiter
- Updates from GitHub, only when the user asks for them, and a list of what is new afterwards
- A log on the own computer, and no telemetry
- Scripts that turn a program into a zip file and a single `.exe`

## Screenshots

| Tabs and start page | Search for commands |
|:---:|:---:|
| <img src="docs/screenshots/tabs.png" alt="Three tabs, one of them with a dot for unsaved changes, and the start page"> | <img src="docs/screenshots/command-search.png" alt="The search for commands with their shortcuts"> |
| **Notices and progress** | **Light** |
| <img src="docs/screenshots/notices.png" alt="Running work with a bar and a button to cancel, and a notice with undo"> | <img src="docs/screenshots/light.png" alt="Icons and colors in the light mode"> |

## Try it

The pictures show **Slipway Example**, a small program in which you can click through every part. You can get it from the [releases](https://github.com/xcruell/Slipway/releases/latest):

- **`Slipway-Example-<version>-x64.zip`** is the one I recommend. Unpack all of it and start `Slipway Example.exe`.
- **`Slipway-Example-<version>-x64.exe`** is a single file. At the first start it unpacks itself to `%LOCALAPPDATA%\Programs\Slipway Example`, which a few virus scanners wrongly find suspicious.

It is not signed, so Windows may show a blue warning at the first start. **More info**, then **Run anyway** gets you past it.

To build it yourself you need Windows 10 22H2 or later and Visual Studio 2026 with the workload **WinUI application development**, including **C++ WinUI app development tools** and **Windows 11 SDK (10.0.26100)**.

```powershell
git clone https://github.com/xcruell/Slipway
cd Slipway
powershell -ExecutionPolicy Bypass -File run.ps1
```

## Use it in a program

1. Add this repository as a submodule: `git submodule add https://github.com/xcruell/Slipway.git external/Slipway`
2. Import `src/Slipway.Core/Slipway.Core.vcxitems` and `src/Slipway/Slipway.vcxitems` in the `.vcxproj`, before `Microsoft.Cpp.targets`.
3. Include `Slipway/Pch.h` in the `pch.h` of the program.
4. Merge `ms-appx:///Slipway/Themes/All.xaml` in `App.xaml`.
5. Give the program an icon with the number 1 in its `.rc` file. The window uses it.

For a release, add a launcher and a package script:

1. Create `src/<Name>.Launcher/<Name>.Launcher.vcxproj` with `ProgramName`, which imports `src/Slipway.Launcher/Slipway.Launcher.props`. The program itself should be in `src/<Name>.App`. If it is somewhere else, set `LauncherApp` and `LauncherResource` as well.
2. Build into `build/Package` if the property `IsPackage` is `true`, with the submodule and not with a folder of Slipway beside the program.
3. Call `New-ProgramPackage` from `scripts/ProgramPackage.ps1`. `package.ps1` does that for the example.
4. Call `ContinueUpdate` at the start of the program and `InstallAfterClosing` at its end. Otherwise it cannot replace itself.

The folder `example` shows how the rest fits together, starting with `Services.h`.

## Rules for new parts

- Something belongs here only if at least two programs need it.
- XAML classes are in files called `Slipway.<Name>.xaml`, because the C++/WinRT headers for them expect this name. They must be listed in `Slipway.vcxitems`, as must new icons. Other files are found by themselves.
- Texts must exist in all languages.
- Every part appears in the example and in `docs/parts.md`.

## Credits

- [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons), © Microsoft Corporation, [MIT License](assets/icons/LICENSE-fluentui-system-icons.txt). Some of them are modified.
- [circle-flags](https://github.com/HatScripts/circle-flags) for the languages, © HatScripts, [MIT License](assets/icons/LICENSE-circle-flags.txt). Modified so that Windows can draw them.

Slipway itself is under the [MIT license](LICENSE).

## Translations

Slipway comes in 22 languages: English, Chinese (simplified), Czech, Dutch, Finnish, French, German, Hungarian, Indonesian, Italian, Japanese, Korean, Norwegian, Polish, Portuguese (Brazil), Romanian, Russian, Spanish, Swedish, Turkish, Ukrainian and Vietnamese.

**All of them were translated by AI, and no native speaker has read them yet.** Some sentences will sound odd, and some may be plain wrong.

If you spot something in your language, I would be glad about your help. [Open an issue](https://github.com/xcruell/Slipway/issues) with the better wording, or send a pull request if you prefer. Even a single word helps, and I will credit you here for it.

The texts are in [`src/Slipway.Core/Language`](src/Slipway.Core/Language), one file per language.
