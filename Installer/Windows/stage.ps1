# Stages a Windows runtime tree for the Inno Setup installer.
#
# Usage:
#   Installer\Windows\stage.ps1 -BuildDir Build -Version 0.1.0
#
# The stage keeps the layout the browser expects at runtime:
#   bin\ladybird.exe, helper .exe files, Qt and vcpkg .dll files
#   share\Lagom\... (fonts, themes, about pages, LICENSES.txt)
#
# It never installs anything into the user's profile. It only produces a directory for ISCC to package.

[CmdletBinding()]
param(
    [string]$BuildDir = "Build",
    [string]$StageDir = "Build\windows-stage",
    [string]$RuntimeDir = "",
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Config = "Release",
    [string]$Version = "0.1.0",
    [string]$MainExecutable = "ladybird.exe",
    [string]$Windeployqt = "",
    [switch]$SkipWindeployqt,
    [switch]$SkipIcon
)

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

function Resolve-RepoPath([string]$Path) {
    if ([IO.Path]::IsPathRooted($Path)) {
        return [IO.Path]::GetFullPath($Path)
    }
    return [IO.Path]::GetFullPath((Join-Path $RepoRoot $Path))
}

$BuildDir = Resolve-RepoPath $BuildDir
$StageDir = Resolve-RepoPath $StageDir

if (Test-Path $StageDir) {
    Remove-Item -LiteralPath $StageDir -Recurse -Force
}
New-Item -ItemType Directory -Path $StageDir -Force | Out-Null

if ($RuntimeDir) {
    $RuntimeDir = Resolve-RepoPath $RuntimeDir
    if (-not (Test-Path (Join-Path $RuntimeDir "bin"))) {
        throw "The prebuilt runtime at '$RuntimeDir' has no bin directory."
    }

    Write-Warning "Packaging a prebuilt runtime. This does not build the current source tree; use it only for installer testing."
    Write-Host "Copying the prebuilt runtime from '$RuntimeDir' into '$StageDir'"
    Copy-Item -Path (Join-Path $RuntimeDir "*") -Destination $StageDir -Recurse -Force

    @"
Lintel installer packaging preview.

This runtime was copied from:
  $RuntimeDir

It was not built from the current Lintel source tree. Expect the payload's own branding and feature set,
not the local Lintel changes.
"@ | Set-Content -LiteralPath (Join-Path $StageDir "BUILD-NOTICE.txt") -Encoding UTF8
} else {
    if (-not (Test-Path (Join-Path $BuildDir "CMakeCache.txt"))) {
        throw "No CMake build directory at '$BuildDir'. Configure and build first, or pass -RuntimeDir."
    }

    Write-Host "Installing the ladybird_Runtime component into '$StageDir'"
    & cmake --install $BuildDir --prefix $StageDir --config $Config --component ladybird_Runtime
    if ($LASTEXITCODE -ne 0) {
        throw "cmake --install failed with exit code $LASTEXITCODE"
    }
}

$BinDir = Join-Path $StageDir "bin"
New-Item -ItemType Directory -Path $BinDir -Force | Out-Null

# The build tree carries the vcpkg runtime DLLs next to the browser executable. The install rules do not always carry
# them on Windows, so copy them from the build output as well. windeployqt adds the Qt DLLs and plugins afterwards.
if (-not $RuntimeDir) {
    $mainCandidates = @(
        (Join-Path $BuildDir $MainExecutable),
        (Join-Path $BuildDir "bin\$MainExecutable"),
        (Join-Path $BuildDir "bin\$Config\$MainExecutable"),
        (Join-Path $BuildDir "$Config\bin\$MainExecutable")
    )
    $builtMain = $mainCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if (-not $builtMain) {
        $builtMain = Get-ChildItem -Path $BuildDir -Filter $MainExecutable -File -Recurse -Depth 4 -ErrorAction SilentlyContinue |
            Select-Object -First 1 -ExpandProperty FullName
    }
    if ($builtMain) {
        $builtDirectory = Split-Path -Parent $builtMain
        $dllDirectories = @(
            $builtDirectory,
            (Join-Path $BuildDir "bin"),
            (Join-Path $BuildDir "bin\$Config")
        ) | Select-Object -Unique

        foreach ($dllDirectory in $dllDirectories) {
            if (-not (Test-Path -LiteralPath $dllDirectory)) {
                continue
            }
            Get-ChildItem -Path $dllDirectory -Filter "*.dll" -File | ForEach-Object {
                Copy-Item -LiteralPath $_.FullName -Destination $BinDir -Force
            }
        }
    }
}

# On Windows the helper processes are found next to the browser executable, so keep every executable in bin/.
Get-ChildItem -Path $StageDir -Recurse -File | Where-Object {
    $_.Name -eq $MainExecutable -or $_.Name -like "ladybird-*.exe"
} | ForEach-Object {
    if ($_.DirectoryName -ne $BinDir) {
        Copy-Item -LiteralPath $_.FullName -Destination $BinDir -Force
        Remove-Item -LiteralPath $_.FullName -Force
    }
}

# WebDriver is a development tool, not part of the browser installation.
foreach ($driverName in @("WebDriver.exe", "ladybird-driver.exe")) {
    Get-ChildItem -Path $StageDir -Recurse -File -Filter $driverName -ErrorAction SilentlyContinue |
        Remove-Item -Force
}

$mainPath = Join-Path $BinDir $MainExecutable
if (-not (Test-Path -LiteralPath $mainPath)) {
    throw "The staged layout has no $MainExecutable in '$BinDir'."
}

$resourceRoot = Join-Path $StageDir "share\Lagom"
if (-not (Test-Path -LiteralPath $resourceRoot)) {
    throw "The staged layout has no resources at '$resourceRoot'."
}

if ($RuntimeDir -and -not $Windeployqt) {
    # A prebuilt runtime already carries its Qt DLLs and plugins.
    $SkipWindeployqt = $true
}

if (-not $SkipWindeployqt) {
    if (-not $Windeployqt) {
        $command = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
        if ($command) {
            $Windeployqt = $command.Source
        }
    }
    if (-not $Windeployqt) {
        # Prefer the installed vcpkg tree. A build package tree contains a windeployqt that points at only one Qt
        # module's package directory, so it cannot resolve sibling modules such as Qt6Positioning.
        $triplet = $env:VCPKG_TARGET_TRIPLET
        if (-not $triplet) {
            $triplet = "x64-windows"
        }
        $installedCandidates = @(
            (Join-Path $BuildDir "vcpkg_installed\$triplet\tools\Qt6\bin\windeployqt.exe"),
            (Join-Path $BuildDir "vcpkg_installed\$triplet\bin\windeployqt.exe")
        )
        $Windeployqt = $installedCandidates | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1

        if (-not $Windeployqt) {
            $found = Get-ChildItem -Path (Join-Path $BuildDir "vcpkg_installed") -Filter "windeployqt.exe" -File -Recurse -ErrorAction SilentlyContinue |
                Select-Object -First 1 -ExpandProperty FullName
            if ($found) {
                $Windeployqt = $found
            }
        }
    }
    if (-not $Windeployqt) {
        $found = Get-ChildItem -Path $BuildDir -Filter "windeployqt.exe" -File -Recurse -Depth 10 -ErrorAction SilentlyContinue |
            Select-Object -First 1 -ExpandProperty FullName
        if ($found) {
            $Windeployqt = $found
        }
    }
    if (-not $Windeployqt) {
        throw "windeployqt.exe was not found. Pass -Windeployqt <path> or -SkipWindeployqt."
    }

    $deployMode = if ($Config -eq "Debug") { "--debug" } else { "--release" }
    Write-Host "Deploying Qt runtime with '$Windeployqt'"
    & $Windeployqt $deployMode --no-translations --compiler-runtime $mainPath
    if ($LASTEXITCODE -ne 0) {
        throw "windeployqt failed with exit code $LASTEXITCODE"
    }

    $platformPlugin = Join-Path $BinDir "platforms\qwindows.dll"
    if (-not (Test-Path -LiteralPath $platformPlugin)) {
        throw "Qt did not deploy the Windows platform plugin to '$platformPlugin'."
    }
}

if (-not $SkipIcon) {
    $iconScript = Join-Path $PSScriptRoot "make-icon.ps1"
    $iconPath = Join-Path $PSScriptRoot "lintel.ico"
    & $iconScript -OutputIco $iconPath
}

Copy-Item -LiteralPath (Join-Path $RepoRoot "LICENSE") -Destination $StageDir -Force
if (Test-Path -LiteralPath (Join-Path $RepoRoot "README.md")) {
    Copy-Item -LiteralPath (Join-Path $RepoRoot "README.md") -Destination $StageDir -Force
}

Set-Content -LiteralPath (Join-Path $StageDir "VERSION") -Value $Version -Encoding ASCII

# Symbols and link-time files never belong in an installer.
Get-ChildItem -Path $StageDir -Recurse -File | Where-Object {
    $_.Extension -in ".pdb", ".lib", ".exp"
} | Remove-Item -Force

Write-Host "Staged Lintel $Version at '$StageDir'"
Write-Host "Run ISCC with: iscc /DAppVersion=$Version /DStageDir=$StageDir Installer\Windows\Lintel.iss"
