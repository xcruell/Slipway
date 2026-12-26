<div align="center">

<img src="assets/icons/app/slipway.svg" width="112" alt="Slipway logo">

# Slipway

**The shared base of my Windows apps: window, themes, settings and more, so that every new one starts with them.**

[![Windows 10 | 11](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4?style=for-the-badge)](#build-the-example)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-9A6BF5?style=for-the-badge)](#build-the-example)
[![WinUI 3](https://img.shields.io/badge/WinUI-3-2CC9B5?style=for-the-badge)](#use-it-in-a-program)
[![License](https://img.shields.io/github/license/xcruell/Slipway?style=for-the-badge&color=F2793A)](LICENSE)

[Features](#features) · [Screenshots](#screenshots) · [Build](#build-the-example) · [Use it](#use-it-in-a-program) · [All parts](docs/parts.md)

<img src="docs/screenshots/settings.png" width="900" alt="The settings page of the example with themes, color styles, light and dark, and background images">

</div>

> [!NOTE]
> Slipway is compiled into each program, so there is no extra DLL. It has no releases of its own and changes whenever one of my programs needs it. [Skerry](https://github.com/xcruell/Skerry), a file manager, is built on it.

## Features

### Window and look

- **A window without the title bar and border of Windows**, but with everything they can do: moving, resizing, docking and the shadow. It opens again where it was closed
- **Six color styles**, each in light and dark, and one with colors of your choice
- **A glass theme** and twelve background images
- **More than two hundred color icons** in the same style

### Controls

- **Tabs**, a split view, and cards that close with a click on their heading
- **Dialogs, menus, switches, sliders**, a choice of colors, and lists and tiles to rearrange by mouse or keyboard
- **Notices** with an action such as undo, and progress that can be cancelled
- **A search for commands** with Ctrl+Shift+P
- **Even scrolling** with the mouse wheel, at a speed the user can choose

### Everything around it

- **A settings page** for appearance, language, shortcuts, scrolling and updates, and a welcome at the very first start
- **Shortcuts that the user can change**
- **Ten languages** that change at once. All translations are AI-generated
- **Recent files**, and the question whether to save before something closes
- **File operations with undo**. Deleted files go to the recycle bin
- **Updates from GitHub**, but only when the user asks for them, and a log on the own computer. No telemetry

## Screenshots

| Tabs | Search for commands |
|:---:|:---:|
| <img src="docs/screenshots/tabs.png" alt="Three tabs, two of them with a dot for unsaved changes"> | <img src="docs/screenshots/command-search.png" alt="The search for commands with their shortcuts"> |
| **Notices and progress** | **Light** |
| <img src="docs/screenshots/notices.png" alt="Running work with a bar and a button to cancel, and a notice with undo"> | <img src="docs/screenshots/light.png" alt="Icons and colors in the light mode"> |

All of them show **Slipway Example**, a program in which every part can be tried.

## Build the example

Requires Windows 10 22H2 or later and Visual Studio 2026 with the workload **WinUI application development**, including **C++ WinUI app development tools** and **Windows 11 SDK (10.0.26100)**.

```powershell
powershell -ExecutionPolicy Bypass -File run.ps1
```

## Use it in a program

1. Add this repository as a submodule: `git submodule add https://github.com/xcruell/Slipway.git external/Slipway`
2. Import `src/Slipway.Core/Slipway.Core.vcxitems` and `src/Slipway/Slipway.vcxitems` in the `.vcxproj`, before `Microsoft.Cpp.targets`.
3. Include `Slipway/Pch.h` in the `pch.h` of the program.
4. Merge `ms-appx:///Slipway/Themes/All.xaml` in `App.xaml`.
5. Give the program an icon with the number 1 in its `.rc` file. The window uses it.

The folder `example` shows how the rest fits together, starting with `Services.h`.

## Rules for new parts

- Something belongs here only if at least two programs need it.
- XAML classes are in files called `Slipway.<Name>.xaml`, because the C++/WinRT headers for them expect this name. They must be listed in `Slipway.vcxitems`, as must new icons. Other files are found by themselves.
- Texts must exist in all languages.
- Every part appears in the example and in `docs/parts.md`.

## License

[MIT](LICENSE). Icons: [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons), © Microsoft Corporation, [MIT License](assets/icons/LICENSE-fluentui-system-icons.txt). Some of them are modified.
