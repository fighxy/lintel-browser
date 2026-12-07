# Builds Lintel from the current source tree on Windows and optionally produces the Inno Setup installer.
#
# This script does not install a toolchain. Run it from a normal PowerShell after installing:
#   - Visual Studio 2022 Build Tools with the "Desktop development with C++" workload;
#   - CMake 3.30+, Ninja, LLVM/clang-cl, pkg-config;
#   - zip and unzip (vcpkg bootstrap needs them).
#
# It imports the Visual Studio developer environment itself, so it also works outside a "Native Tools" prompt.

[CmdletBinding()]
param(
    [string]$Version = "0.1.0",
    [ValidateSet("Debug", "Release")]
    [string]$Preset = "Release",
    [int]$Jobs = 0,
    [switch]$SkipInstaller,
    [switch]$SkipStage
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
Set-Location $RepoRoot

function Import-VisualStudioEnvironment {
    if ($env:VCINSTALLDIR) {
        return
    }

    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path -LiteralPath $vswhere)) {
        throw "Visual Studio Build Tools are not installed. Install the 'Desktop development with C++' workload."
    }

    $installation = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $installation) {
        throw "Visual Studio is installed, but its C++ toolset is not."
    }

    $devCmd = Join-Path $installation "Common7\Tools\VsDevCmd.bat"
    if (-not (Test-Path -LiteralPath $devCmd)) {
        throw "VsDevCmd.bat was not found under '$installation'."
    }

    $environment = & cmd.exe /c "`"$devCmd`" -arch=amd64 -host_arch=amd64 >nul && set"
    foreach ($line in $environment) {
        if ($line -match '^([^=]+)=(.*)$') {
            Set-Item -Path "Env:$($matches[1])" -Value $matches[2]
        }
    }
}

Import-VisualStudioEnvironment

# LLVM and Git's unzip are commonly installed outside the PATH that VsDevCmd sets.
$extraPaths = @(
    "C:\Program Files\LLVM\bin",
    "C:\Program Files\Git\usr\bin"
)
foreach ($path in $extraPaths) {
    if ((Test-Path -LiteralPath $path) -and (-not ($env:PATH -split ';' | Where-Object { $_ -eq $path }))) {
        $env:PATH = "$path;$env:PATH"
    }
}

foreach ($tool in @("cmake.exe", "ninja.exe", "clang-cl.exe", "pkg-config.exe")) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "$tool was not found. Install the build prerequisites listed at the top of this script."
    }
}
if (-not ((Get-Command zip.exe -ErrorAction SilentlyContinue) -or (Get-Command 7z.exe -ErrorAction SilentlyContinue))) {
    throw "zip.exe (or 7z.exe) was not found. vcpkg needs it to unpack sources."
}

$python = Get-Command py.exe -ErrorAction SilentlyContinue
if ($python) {
    $pythonCommand = $python.Source
    $pythonArguments = @("-3")
} else {
    $python = Get-Command python.exe -ErrorAction SilentlyContinue
    if (-not $python) {
        throw "Python 3 was not found."
    }
    $pythonCommand = $python.Source
    $pythonArguments = @()
}

$buildArguments = @("Meta\ladybird.py", "build", "--preset", $Preset)
if ($Jobs -gt 0) {
    $buildArguments += @("--jobs", "$Jobs")
}

Write-Host "Building Lintel with preset $Preset"
& $pythonCommand @pythonArguments @buildArguments
if ($LASTEXITCODE -ne 0) {
    throw "The build failed with exit code $LASTEXITCODE"
}

$buildDirectory = Join-Path $RepoRoot ("Build\" + $Preset.ToLowerInvariant())

if (-not $SkipStage) {
    $stageArguments = @{
        BuildDir = $buildDirectory
        StageDir = "Build\windows-stage"
        Config = $Preset
        Version = $Version
    }
    & (Join-Path $PSScriptRoot "stage.ps1") @stageArguments
    if ($LASTEXITCODE -ne 0) {
        throw "Staging failed with exit code $LASTEXITCODE"
    }
}

if (-not $SkipInstaller) {
    $iscc = (Get-Command iscc.exe -ErrorAction SilentlyContinue).Source
    if (-not $iscc) {
        $candidates = @(
            (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 6\ISCC.exe"),
            "C:\Program Files (x86)\Inno Setup 6\ISCC.exe",
            "C:\Program Files\Inno Setup 6\ISCC.exe"
        )
        $iscc = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    }
    if (-not $iscc) {
        throw "Inno Setup 6 was not found. Install it, or run with -SkipInstaller."
    }

    $numericVersion = ($Version -split '-')[0]
    $stage = (Resolve-Path "Build\windows-stage").Path
    $output = (Resolve-Path "Build").Path + "\packages"
    New-Item -ItemType Directory -Path $output -Force | Out-Null

    & $iscc `
        "/DAppVersion=$Version" `
        "/DVersionInfoVersion=$numericVersion" `
        "/DStageDir=$stage" `
        "/DOutputDir=$output" `
        "Installer\Windows\Lintel.iss"
    if ($LASTEXITCODE -ne 0) {
        throw "ISCC failed with exit code $LASTEXITCODE"
    }

    Write-Host "Installer: $output\Lintel-$Version-x64-setup.exe"
}
