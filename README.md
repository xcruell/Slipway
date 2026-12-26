# Slipway

The shared base of my Windows apps: window, themes, settings and more, written in C++ with WinUI 3. It is compiled into each program, so there is no extra DLL.

It contains, among other things:

- a window without the title bar and border of Windows, but with everything they can do
- six color styles in light and dark, own colors, a glass theme and background images
- dialogs, menus, switches, sliders, lists to rearrange and a split view
- a settings page, ten languages, updates from GitHub, a log and file operations with undo

**Slipway Example** shows all of it. [docs/parts.md](docs/parts.md) lists every part. [Skerry](https://github.com/xcruell/Skerry) is built on Slipway.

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
