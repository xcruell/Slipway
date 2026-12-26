# Slipway

The shared base of my Windows apps: window, themes, settings and more, written in C++ with WinUI 3. It is compiled into each program, so there is no extra DLL.

> [!NOTE]
> Just started. So far, it contains only the title bar, a few colors and sizes, and a sample program.

## Build

Requires Windows 10 22H2 or later and Visual Studio 2026 with the workload **WinUI application development**, including **C++ WinUI app development tools** and **Windows 11 SDK (10.0.26100)**.

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

This builds the program in `sample`.

## Use it in a program

1. Import `src/Slipway/Slipway.vcxitems` in the `.vcxproj`, before `Microsoft.Cpp.targets`.
2. Merge the dictionaries from `ms-appx:///Slipway/Themes/` in `App.xaml`.
3. Use the controls with `xmlns:slipway="using:Slipway"`.

## Rules for new parts

- XAML classes are in files called `Slipway.<Name>.xaml`, because the C++/WinRT headers for them expect this name.
- Every new file must be listed in `Slipway.vcxitems`.

## License

[MIT](LICENSE)
