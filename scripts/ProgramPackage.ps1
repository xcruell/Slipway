# Makes the package of a program that uses Slipway: a folder, a zip file and a single program that contains everything.
# The program builds in build\Package if IsPackage is true, each project in a folder with its own name.
. "$PSScriptRoot\VisualStudio.ps1"
. "$PSScriptRoot\SingleProgram.ps1"

# The package contains the Slipway of external\Slipway, which must be the one that was tested.
function Assert-SlipwayIsPublished([string]$Repository) {
    $working = Join-Path (Split-Path $Repository) 'Slipway'
    if (-not (Test-Path "$working\.git")) { return }
    $tested = & git -C $working rev-parse HEAD
    $packed = & git -C "$Repository\external\Slipway" rev-parse HEAD
    if ((& git -C $working status --porcelain -- . ':!CLAUDE.md') -or $tested -ne $packed) {
        throw 'Slipway has changed. Commit and push it, then let external\Slipway use it.'
    }
}

# The program shows them after an update.
function Assert-HasReleaseNotes([string]$Folder, [string]$Version) {
    foreach ($file in Get-ChildItem "$Folder\assets\whats-new\*.md") {
        $newest = Get-Content $file.FullName -TotalCount 1
        if ($newest -ne "# $Version") { throw "$($file.Name) says nothing about version $Version." }
    }
    if (-not (Test-Path "$Folder\assets\whats-new\en.md")) { throw 'assets\whats-new\en.md is missing.' }
}

# Removes what only developers need, and the texts of WinUI in languages that no program of Slipway speaks.
function Remove-UnusedFiles([string]$Folder) {
    Remove-Item "$Folder\*" -Include '*.pdb', '*.lib', '*.exp', '*.ilk'
    # Belongs to a restart function of the Windows App SDK that Slipway does not use.
    Remove-Item "$Folder\RestartAgent.exe"
    # Windows expects each language in a folder right here. See Language.cpp, the names are also the tags there.
    $languages = 'cs-CZ', 'de-DE', 'en-us', 'es-ES', 'fi-FI', 'fr-FR', 'hu-HU', 'id-ID', 'it-IT', 'ja-JP', 'ko-KR',
                 'nb-NO', 'nl-NL', 'pl-PL', 'pt-BR', 'ro-RO', 'ru-RU', 'sv-SE', 'tr-TR', 'uk-UA', 'vi-VN', 'zh-CN'
    foreach ($language in $languages) {
        if (-not (Test-Path "$Folder\$language\*.dll.mui")) { throw "WinUI has no texts for $language." }
    }
    Get-ChildItem $Folder -Directory |
        Where-Object { $_.Name -notin $languages -and (Test-Path "$($_.FullName)\*.dll.mui") } |
        Remove-Item -Recurse
}

# Other computers may lack the C++ runtime.
function Add-Runtime([string]$Folder) {
    $runtime = @(Get-ChildItem "$(Get-VisualStudioPath)\VC\Redist\MSVC\*\x64\Microsoft.VC145.CRT" -Directory | Sort-Object FullName)
    if ($runtime.Count -eq 0) { throw 'The C++ runtime (Microsoft.VC145.CRT) was not found in Visual Studio.' }
    Copy-Item "$($runtime[-1].FullName)\*.dll" $Folder
}

# Those of icons and other parts are already there. These belong to the libraries of every program.
function Add-Licenses([string]$Repository, [string]$Folder, [hashtable]$More) {
    $licenses = @{
        'packages\microsoft.windows.cppwinrt\*\LICENSE'              = 'LICENSE-cppwinrt.txt'
        'packages\microsoft.windows.implementationlibrary\*\LICENSE' = 'LICENSE-wil.txt'
        'packages\microsoft.windowsappsdk.winui\*\license.txt'       = 'LICENSE-windows-app-sdk.txt'
        'packages\microsoft.windowsappsdk.winui\*\NOTICE.txt'        = 'NOTICE-winui.txt'
        'packages\microsoft.windowsappsdk.base\*\NOTICE.txt'         = 'NOTICE-windows-app-sdk.txt'
        'packages\microsoft.web.webview2\*\LICENSE.txt'              = 'LICENSE-webview2.txt'
        'packages\microsoft.web.webview2\*\NOTICE.txt'               = 'NOTICE-webview2.txt'
    } + $More
    foreach ($license in $licenses.GetEnumerator()) {
        $source = @(Get-Item "$Repository\$($license.Key)" | Sort-Object FullName)
        if ($source.Count -eq 0) { throw "License not found: $($license.Key)" }
        Copy-Item $source[-1].FullName "$Folder\licenses\$($license.Value)"
    }
}

# Licenses: further license files, as path in the repository = name in the package.
# App and Launcher: the two projects, as paths in the repository.
function New-ProgramPackage([string]$Repository, [string]$Name, [hashtable]$Licenses = @{},
                            [string]$App = "src\$Name.App\$Name.App.vcxproj",
                            [string]$Launcher = "src\$Name.Launcher\$Name.Launcher.vcxproj") {
    # The example is part of Slipway and has no other one.
    if ($Repository -ne (Split-Path $PSScriptRoot)) { Assert-SlipwayIsPublished $Repository }

    # Folders of its own, so that no files of earlier builds end up in the package.
    $output = "$Repository\build\Package"
    foreach ($old in $output, "$Repository\build\obj\Package") {
        if (Test-Path $old) { Remove-Item -Recurse -Force $old }
    }
    foreach ($project in $App, $Launcher) {
        Invoke-MSBuild -Project "$Repository\$project" -Configuration 'Release' -Properties '-p:IsPackage=true'
    }

    # The program folder contains only the small launcher and the folder app with everything else.
    $root = "$output\$Name"
    $folder = "$root\app"
    New-Item -ItemType Directory $root | Out-Null
    Copy-Item "$output\$([System.IO.Path]::GetFileNameWithoutExtension($Launcher))\$Name.exe" $root
    Copy-Item -Recurse "$output\$([System.IO.Path]::GetFileNameWithoutExtension($App))" $folder
    Remove-UnusedFiles $folder
    Add-Runtime $folder
    Add-Licenses $Repository $folder $Licenses

    # The names of everything in the program folder that belongs to the program. An update replaces these files and leaves
    # all others alone.
    $list = "$folder\package-contents.txt"
    $names = @(Get-ChildItem $root -Force | ForEach-Object Name)
    # UTF-8 without BOM, unlike Set-Content.
    [System.IO.File]::WriteAllLines($list, $names)

    $version = (Get-Item "$folder\$Name.exe").VersionInfo.ProductVersion
    Assert-HasReleaseNotes $folder $version
    # GitHub allows no spaces in the names of files. Release.cpp looks for this name.
    $download = "$output\$($Name.Replace(' ', '-'))-$version-x64"
    $zip = "$download.zip"
    # Not Compress-Archive: it writes backslashes into the paths, which violates the zip format.
    & "$env:SystemRoot\System32\tar.exe" -a -cf $zip -C $output $Name
    if ($LASTEXITCODE -ne 0) { throw "Creating the zip file failed (exit code $LASTEXITCODE)." }
    $single = "$download.exe"
    New-SingleProgram -Folder $root -Launcher "$root\$Name.exe" -Version $version -Program $single
    Write-Host "Program folder: $root" -ForegroundColor Green
    Write-Host "Zip file:       $zip" -ForegroundColor Green
    Write-Host "Single program: $single" -ForegroundColor Green
}
