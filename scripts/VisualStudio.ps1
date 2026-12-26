# Finds Visual Studio and calls MSBuild. Used by build.ps1 and test.ps1.

function Get-VisualStudioPath {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { throw "vswhere.exe not found. Is Visual Studio installed?" }

    # Older installations on the same machine lack the WinUI tools, so ask for them explicitly.
    $path = & $vswhere -latest -version '[18.0,19.0)' -property installationPath `
        -requires Microsoft.VisualStudio.Component.WindowsAppSdkSupport.Cpp
    if (-not $path) { throw "No Visual Studio 2026 with 'C++ WinUI app development tools' found." }
    return $path
}

function Invoke-MSBuild {
    param(
        [Parameter(Mandatory)][string]$Project,
        [Parameter(Mandatory)][string]$Configuration,
        [string[]]$Properties = @()
    )

    $msbuild = Join-Path (Get-VisualStudioPath) 'MSBuild\Current\Bin\amd64\MSBuild.exe'
    if (-not (Test-Path $msbuild)) { throw "MSBuild.exe not found: $msbuild" }

    # Output goes to the console, not into the return value of this function.
    & $msbuild $Project -restore -m -nologo -v:minimal "-p:Configuration=$Configuration" -p:Platform=x64 @Properties | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Build failed (exit code $LASTEXITCODE)." }
}
